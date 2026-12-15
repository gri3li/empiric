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
#include <stdexcept>
#include <string>
#include <vector>

#include "cli11/formatter.h"
#include "definition.h"
#include "fuse_api.h"
#include "listen.h"
#include "log/log.h"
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
TF_Server* StartServerWithoutSignals(const std::string& address) {
    sigset_t signals, old;
    sigemptyset(&signals);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGTERM);
    sigaddset(&signals, SIGHUP);
    pthread_sigmask(SIG_BLOCK, &signals, &old);
    TF_Server* server = nullptr;
    try {
        server = empiric::tf::StartServer(address);
    } catch (...) {
        pthread_sigmask(SIG_SETMASK, &old, nullptr);
        throw;
    }
    pthread_sigmask(SIG_SETMASK, &old, nullptr);
    return server;
}

// Mounts the graph of `definition`, and the resources of the server at `target`, at
// `mountpoint` and serves them until the unmount or a signal; with -vvv FUSE
// logs every request. Returns the exit code.
int Serve(
    empiric::Definition& definition,
    const std::string& target,
    const std::string& mountpoint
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
    if (empiric::log::Enabled(empiric::log::kDebug)) {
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
        empiric::log::Info(empiric::log::kDone, "mounted at " + mountpoint + ", server " + target);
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
    // The command line, with no variables of the environment: what it says is
    // all there is. source and target are positional, as those of mount(8):
    // empiricd graph.pbtxt /mnt/graph.
    CLI::App app(
        "Runs a runtime of TensorFlow in the foreground and exposes it as a virtual filesystem.",
        "empiricd"
    );
    app.formatter(std::make_shared<empiric::cli11::Formatter>());
    // A flag says what it does; an option names its value. Both start with a
    // small letter and have no period, as in mount -h.
    app.set_help_flag("-h,--help", "print this help and exit");
    app.set_version_flag("--version", "empiricd 0.1.0", "print the version and exit");
    std::string graph;
    std::string mountpoint;
    std::string host = "127.0.0.1";
    int port = 1561;
    int verbosity = 0;
    app.add_option(
           "source",
           graph,
           "the file of the graph to mount, a GraphDef: .pbtxt is text, any other name binary"
    )
        ->type_name("<path>")
        ->required();
    app.add_option("target", mountpoint, "the directory to mount the graph at")
        ->type_name("<dir>")
        ->required();
    app.add_option("--host", host, "the address to listen at, 0.0.0.0 for all")
        ->type_name("<address>")
        ->capture_default_str();
    app.add_option("--port", port, "the port of the server of TensorFlow")
        ->type_name("<n>")
        ->check(CLI::Range(1, 65535).description("")) // the range is in its errors
        ->capture_default_str();
    app.add_flag(
           "-v,--verbose",
           verbosity,
           "print more: -v what is done, -vv the warnings of TensorFlow too,\n"
           "-vvv every request of FUSE and all the logs of TensorFlow"
    )
        ->default_str(""); // a count: its default 0 says nothing
    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& error) {
        // --help and --version come as errors with the code 0.
        if (error.get_exit_code() == static_cast<int>(CLI::ExitCodes::Success)) {
            return app.exit(error);
        }
        empiric::log::Setup("empiricd", 0);
        empiric::log::Error(error.what());
        return 2;
    }
    // Before TensorFlow logs anything.
    empiric::log::Setup("empiricd", verbosity);
    try {
        empiric::listen::At(host, port);
    } catch (const std::invalid_argument& error) {
        empiric::log::Error(std::string("--host: ") + error.what());
        return 2;
    }
    const std::string address = empiric::listen::Address(host, port);

    // Lives until the unmount. The server is never freed: see tf/server.h.
    std::unique_ptr<empiric::Definition> definition;
    try {
        definition = std::make_unique<empiric::Definition>(graph);
        StartServerWithoutSignals(address);
    } catch (const std::exception& error) {
        empiric::log::Error(error.what());
        return 1;
    }
    empiric::log::Info(empiric::log::kDone, "loaded " + graph);
    if (!definition->ReadOnly().empty()) {
        empiric::log::Warning("the graph is read-only: " + definition->ReadOnly());
    }
    return Serve(*definition, "grpc://" + address, mountpoint);
}
