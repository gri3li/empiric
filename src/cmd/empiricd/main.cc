// empiricd: a graph as a file system, a file per node, and a server of
// TensorFlow for it. The layout of the tree is in inner/layout/location.h.
//
// It runs in the foreground, from the start to the end, all in main():
// command line → definition (read, checked by TensorFlow) → server → mount → the
// loop of FUSE → unmount. empiricd runs no graph: clients run on its server.
// SIGINT, SIGTERM, SIGHUP or fusermount3 -u <dir> end the loop.
//
// The GraphDef is the truth of the definition (docs/architecture.md): it is in
// graph::Store (inner/graph/store.h); the operations of FUSE, in
// handlers/, get it in the Container (container.h) and make the tree from it
// on demand. Every change goes through graph::Committer, which has TensorFlow check
// it and saves the graph to its file.

#include "cmd/empiricd/handlers/main.h"

#include <CLI/CLI.hpp>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/daemon/debug_flusher.h"
#include "cmd/empiricd/inner/daemon/fuse_log_router.h"
#include "cmd/empiricd/inner/daemon/fuse_server.h"
#include "cmd/empiricd/inner/daemon/graph_locker.h"
#include "cmd/empiricd/inner/daemon/listen_binder.h"
#include "cmd/empiricd/inner/daemon/signal_gate.h"
#include "cmd/empiricd/inner/daemon/tf_server.h"
#include "cmd/empiricd/inner/graph/saver.h"
#include "inner/cli11/formatter.h"
#include "inner/endpoint/endpoint.h"
#include "inner/log/logger.h"
#include "inner/log/tensorflow_sink.h"
#include "inner/mounts/mount.h"
#include "inner/mounts/registry.h"
#include "inner/op/library_loader.h"
#include "inner/version/formatter.h"

// Not `daemon`, which is a function of libc.
namespace startup = empiric::cmd::empiricd::inner::daemon;
namespace handlers = empiric::cmd::empiricd::handlers;

int main(int argc, char* argv[]) {
    // Before any thread starts: see startup::SignalGate.
    const startup::SignalGate gate;
    gate.Block();
    // All the messages go through it, those of TensorFlow by the sink.
    empiric::inner::log::Logger logger;
    empiric::inner::log::TensorFlowSink tensorflow_sink(logger);
    // The command line, with no variables of the environment: what it says is
    // all there is. source and target are positional, as those of mount(8):
    // empiricd graph.pbtxt /mnt/graph.
    CLI::App app(
        "Run a runtime of TensorFlow in the foreground and expose it as a file system",
        "empiricd"
    );
    app.formatter(std::make_shared<empiric::inner::cli11::Formatter>());
    // A flag says what it does; an option names its value. Both start with a
    // capital letter and have no period.
    app.set_help_flag("-h,--help", "Print this help and exit");
    // -V: TensorFlow as loaded, then empiric, as empiric -V.
    app.set_version_flag(
        "-V,--version",
        [] { return empiric::inner::version::Formatter().Format(); },
        "Print the versions and exit"
    );
    std::string graph;
    std::string mountpoint;
    std::string listen = "127.0.0.1:1561";
    std::vector<std::string> libraries;
    int verbosity = 0;
    app.add_option("source", graph, "The graph to mount: a .pbtxt or .pb file")
        ->type_name("<path>")
        ->required();
    app.add_option("target", mountpoint, "Where to mount it")->type_name("<dir>")->required();
    app.add_option(
           "-l,--listen",
           listen,
           "Where to listen: <host:port>, <host> or :<port>; 0.0.0.0 for all"
    )
        ->type_name("<host:port>")
        ->capture_default_str();
    app.add_option(
           "--op-library",
           libraries,
           "A library of custom ops to load, a .so as of tf.load_op_library"
    )
        ->type_name("<path>")
        // One value an --op-library, so that the next argument is not one.
        ->allow_extra_args(false);
    app.add_flag(
           "-v,--verbose",
           verbosity,
           "Print more: -v WARNING, -vv INFO, -vvv DEBUG" // inner::log::Logger
    )
        ->default_str(""); // a count: its default 0 says nothing
    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& error) {
        // --help and --version come as errors with the code 0.
        if (error.get_exit_code() == static_cast<int>(CLI::ExitCodes::Success)) {
            return app.exit(error);
        }
        logger.Setup("EMPIRICD", 0, empiric::inner::log::Logger::Format::kDaemon);
        logger.Error(error.what());

        return 2;
    }
    // Before TensorFlow logs anything.
    logger.Setup("EMPIRICD", verbosity, empiric::inner::log::Logger::Format::kDaemon);
    tensorflow_sink.Attach();
    const startup::FuseLogRouter router(logger);
    router.Install();
    std::string address;
    ::empiric::inner::endpoint::Endpoint endpoint;
    try {
        endpoint = ::empiric::inner::endpoint::Endpoint::Parse(
            listen,
            {.host = "127.0.0.1", .port = 1561}
        );
        const startup::ListenBinder binder;
        address = binder.At(endpoint.Text());
    } catch (const std::invalid_argument& error) {
        logger.Error(std::string("--listen: ") + error.what());

        return 2;
    }
    // Here, not by gRPC, whose error says neither who holds it nor what is free.
    if (!endpoint.Free()) {
        logger.Error("--listen: " + endpoint.InUse());

        return 1;
    }

    // Next to the graph, the one place for it: a graph has a logdir, as a
    // mount has a graph.
    const std::filesystem::path events = ::empiric::inner::mounts::Mount::Logdir(graph);
    const empiric::inner::mounts::Registry mounts;
    const startup::GraphLocker locker(logger, mounts);
    if (!locker.Lock(events, graph)) {
        return 1;
    }
    // Before the graph is read, which may have their ops. Absolute, for the
    // clients, which load them too.
    const empiric::inner::op::LibraryLoader library_loader;
    for (std::string& library : libraries) {
        library = std::filesystem::absolute(library).lexically_normal().string();
        try {
            library_loader.Load(library);
        } catch (const std::exception& error) {
            logger.Error(std::string("--op-library: ") + error.what());

            return 1;
        }
    }
    const empiric::cmd::empiricd::inner::files::Info info{
        .server = "grpc://" + address,
        .logdir = events.string(),
        .op_libraries = libraries,
    };
    // Lives until the unmount. The server is never freed: see inner/daemon/tf_server.h.
    std::unique_ptr<empiric::cmd::empiricd::Container> container;
    try {
        container = std::make_unique<empiric::cmd::empiricd::Container>(graph, info, logger);
        const startup::TfServer tf_server;
        tf_server.Start(address);
    } catch (const std::exception& error) {
        logger.Error(error.what());

        return 1;
    }
    const std::string& read_only = container->graph_committer().ReadOnly();
    logger.Info("loaded " + graph);
    if (!read_only.empty()) {
        logger.Warning("the graph is read-only: " + read_only);
    }
    container->store().Read(
        [&container](const empiric::cmd::empiricd::inner::graph::Graph& loaded) {
            // As saved: no tmp/.
            container->publisher().Publish(
                empiric::cmd::empiricd::inner::graph::Saver::Persistent(loaded.def)
            );
        }
    );
    // The dumps of Debugger V2 that the runs of empiric node run --debug
    // write on this server, to the disk each second.
    const startup::DebugFlusher dumps(events.string());
    const startup::FuseServer server(gate, logger);

    return server.Serve(handlers::Main(), container.get(), graph, info, mountpoint);
}
