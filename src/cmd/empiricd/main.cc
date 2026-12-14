// empiricd: a graph as a file system, a file per node, and a server of
// TensorFlow for it. The layout of the tree is in layout/layout.h.
//
// It runs in the foreground, from the start to the end, all in main():
// command line → definition (read, checked by TensorFlow) → server → mount → the
// loop of FUSE → unmount. empiricd runs no graph: clients run on its server.
// SIGINT, SIGTERM, SIGHUP or fusermount3 -u <dir> end the loop.
//
// The GraphDef is the truth of the definition (ARCHITECTURE.md): it is in the
// Definition (definition.h), which the operations of FUSE, in operations/, get in the
// mount (mount.h) as private_data; they make the tree from it on demand. Every
// change goes through the Definition, which has TensorFlow check it and saves the
// graph to its file.

#include <CLI/CLI.hpp>
#include <csignal>
#include <cstdio>
#include <exception>
#include <memory>
#include <string>
#include <vector>

#include "cli11/formatter.h"
#include "definition.h"
#include "fuse_api.h"
#include "mount.h"
#include "operations/create.h"
#include "operations/flush.h"
#include "operations/getattr.h"
#include "operations/init.h"
#include "operations/mkdir.h"
#include "operations/open.h"
#include "operations/read.h"
#include "operations/readdir.h"
#include "operations/release.h"
#include "operations/rename.h"
#include "operations/truncate.h"
#include "operations/unlink.h"
#include "operations/utimens.h"
#include "operations/write.h"
#include "tf/server.h"

namespace {

// Starts the server with SIGINT, SIGTERM and SIGHUP blocked. Its threads keep
// the mask, so these signals come to the main thread, where the loop of FUSE
// waits for them. The threads of FUSE block them too.
TF_Server* StartServerWithoutSignals(int port) {
    sigset_t signals, old;
    sigemptyset(&signals);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGTERM);
    sigaddset(&signals, SIGHUP);
    pthread_sigmask(SIG_BLOCK, &signals, &old);
    TF_Server* server = nullptr;
    try {
        server = empiric::tf::StartServer(port);
    } catch (...) {
        pthread_sigmask(SIG_SETMASK, &old, nullptr);
        throw;
    }
    pthread_sigmask(SIG_SETMASK, &old, nullptr);
    return server;
}

// Mounts the graph of `definition`, and the resources of the server at `target`, at
// `mountpoint` and serves them until the unmount or a signal; `debug` has FUSE
// log every request. Returns the exit code.
int Serve(
    empiric::Definition& definition,
    const std::string& target,
    const std::string& mountpoint,
    bool debug
) {
    fuse_operations operations{};
    operations.init = empiric::Init;
    operations.getattr = empiric::GetAttr;
    operations.read = empiric::Read;
    operations.readdir = empiric::ReadDir;
    operations.create = empiric::Create;
    operations.open = empiric::Open;
    operations.write = empiric::Write;
    operations.truncate = empiric::Truncate;
    operations.flush = empiric::Flush;
    operations.fsync = empiric::FSync;
    operations.release = empiric::Release;
    operations.unlink = empiric::Unlink;
    operations.mkdir = empiric::MkDir;
    operations.rmdir = empiric::RmDir;
    operations.rename = empiric::Rename;
    operations.utimens = empiric::UTimeNs;
    empiric::Mount mount(definition, target);

    // FUSE gets only the arguments made here from the options of empiricd.
    std::vector<char*> argv = {const_cast<char*>("empiricd")};
    if (debug) {
        argv.push_back(const_cast<char*>("-d"));
    }
    fuse_args args = FUSE_ARGS_INIT(static_cast<int>(argv.size()), argv.data());
    fuse* fuse = fuse_new(&args, &operations, sizeof(operations), &mount);
    fuse_opt_free_args(&args);
    if (!fuse) {
        return 1; // FUSE has printed why
    }
    int code = 1;
    if (fuse_mount(fuse, mountpoint.c_str()) == 0) {
        fuse_session* session = fuse_get_session(fuse);
        if (fuse_set_signal_handlers(session) == 0) {
            // The API of FUSE 3.1: no clone of /dev/fuse per thread.
            const int result = fuse_loop_mt(fuse, 0);
            code = result < 0 ? 1 : 0;
            fuse_remove_signal_handlers(session);
        }
        fuse_unmount(fuse);
    }
    fuse_destroy(fuse);
    return code;
}

} // namespace

int main(int argc, char* argv[]) {
    // The command line: a flag wins over its variable, a variable over the
    // default; an empty variable counts as not set.
    CLI::App app(
        "Mounts a graph of TensorFlow as a read-only file system and runs a\n"
        "server of TensorFlow at grpc://localhost:<port>, in the foreground.\n"
        "SIGINT or SIGTERM unmounts and exits; so does fusermount3 -u.",
        "empiricd"
    );
    app.formatter(std::make_shared<empiric::cli11::Formatter>());
    app.set_version_flag("--version", "empiricd 0.1.0");
    app.footer(
        "variables of TensorFlow:\n"
        "  TF_CPP_MIN_LOG_LEVEL   0 shows all its logs, 1 hides INFO, 2 WARNING too, 3 ERROR too"
    );
    std::string graph;
    std::string mountpoint;
    int port = 2222;
    bool debug = false;
    app.add_option("--graph", graph, "the GraphDef: .pbtxt is text, any other name binary")
        ->envname("EMPIRIC_GRAPH")
        ->type_name("<path>")
        ->required();
    app.add_option("--mountpoint", mountpoint, "the directory to mount the graph at")
        ->envname("EMPIRIC_MOUNTPOINT")
        ->type_name("<dir>")
        ->required();
    // The range is checked in the callback, not by check(): CLI11 silently
    // drops a variable whose value fails a check, but reports a callback that
    // throws, for the flag and the variable alike.
    app.add_option_function<int>(
           "--port",
           [&port](const int& value) {
               if (value < 1 || value > 65535) {
                   throw CLI::ValidationError("--port", std::to_string(value) + " not in 1..65535");
               }
               port = value;
           },
           "the port of the server of TensorFlow, on all the interfaces"
    )
        ->envname("EMPIRIC_PORT")
        ->type_name("<n>")
        ->default_str(std::to_string(port));
    app.add_flag("--debug", debug, "log every request of FUSE")->envname("EMPIRIC_DEBUG");
    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& error) {
        // --help and --version come as errors with the code 0.
        if (error.get_exit_code() == static_cast<int>(CLI::ExitCodes::Success)) {
            return app.exit(error);
        }
        std::fprintf(stderr, "empiricd: %s\n", error.what());
        return 2;
    }

    // Lives until the unmount. The server is never freed: see tf/server.h.
    std::unique_ptr<empiric::Definition> definition;
    try {
        definition = std::make_unique<empiric::Definition>(graph);
        StartServerWithoutSignals(port);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "empiricd: %s\n", error.what());
        return 1;
    }
    if (!definition->ReadOnly().empty()) {
        std::fprintf(
            stderr,
            "empiricd: the graph is read-only: %s\n",
            definition->ReadOnly().c_str()
        );
    }
    return Serve(*definition, "grpc://localhost:" + std::to_string(port), mountpoint, debug);
}
