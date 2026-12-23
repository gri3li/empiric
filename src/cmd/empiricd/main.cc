// empiricd: a graph as a file system, a file per node, and a server of
// TensorFlow for it. The layout of the tree is in layout/layout.h.
//
// It runs in the foreground, from the start to the end, all in main():
// command line → definition (read, checked by TensorFlow) → server → mount → the
// loop of FUSE → unmount. empiricd runs no graph: clients run on its server.
// SIGINT, SIGTERM, SIGHUP or fusermount3 -u <dir> end the loop.
//
// The GraphDef is the truth of the definition (docs/architecture.md): it is in
// the Definition (inner/graph/definition.h); the operations of FUSE, in
// operations/, get it in the Container (container.h) and make the tree from it
// on demand. Every change goes through the Definition, which has TensorFlow check
// it and saves the graph to its file.

#include <CLI/CLI.hpp>
#include <cerrno>
#include <csignal>
#include <cstdarg>
#include <cstdio>
#include <cstring>
#include <exception>
#include <fcntl.h>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <sys/file.h>
#include <unistd.h>
#include <utility>
#include <vector>

#include "cli11/formatter.h"
#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/daemon/listen.h"
#include "cmd/empiricd/operations/create.h"
#include "cmd/empiricd/operations/flush.h"
#include "cmd/empiricd/operations/getattr.h"
#include "cmd/empiricd/operations/init.h"
#include "cmd/empiricd/operations/mkdir.h"
#include "cmd/empiricd/operations/open.h"
#include "cmd/empiricd/operations/read.h"
#include "cmd/empiricd/operations/readdir.h"
#include "cmd/empiricd/operations/release.h"
#include "cmd/empiricd/operations/rename.h"
#include "cmd/empiricd/operations/truncate.h"
#include "cmd/empiricd/operations/unlink.h"
#include "cmd/empiricd/operations/utimens.h"
#include "cmd/empiricd/operations/write.h"
#include "endpoint/endpoint.h"
#include "events/events.h"
#include "log/log.h"
#include "mounts/mounts.h"
#include "tf/server.h"
#include "tfdbg/tfdbg.h"
#include "version/version.h"

namespace {

// The messages of FUSE, as the scope FUSE of the log, by the levels of -v. FUSE may write a line in parts: a part waits for the
// rest of its line, in its thread. "fuse: ", with which FUSE starts some, is
// the scope already.
void LogOfFuse(fuse_log_level level, const char* format, va_list arguments) {
    thread_local std::string line;
    va_list copy;
    va_copy(copy, arguments);
    const int size = std::vsnprintf(nullptr, 0, format, copy);
    va_end(copy);
    if (size <= 0) {
        return;
    }
    std::string part(static_cast<std::size_t>(size) + 1, '\0');
    std::vsnprintf(part.data(), part.size(), format, arguments);
    part.resize(static_cast<std::size_t>(size));
    line += part;
    if (!line.ends_with('\n')) {
        return;
    }
    std::string message = std::move(line);
    line.clear();
    if (message.starts_with("fuse: ")) {
        message.erase(0, 6);
    }
    using empiric::log::Level;
    const Level ours = level <= FUSE_LOG_ERR ? Level::kError
        : level <= FUSE_LOG_NOTICE           ? Level::kWarning
        : level == FUSE_LOG_INFO             ? Level::kInfo
                                             : Level::kDebug;
    empiric::log::Write(empiric::log::Scope::kFuse, ours, message);
}

// The signals that end empiricd: SIGINT, SIGTERM and SIGHUP. main() blocks
// them first, so every thread it starts, those of the server among them,
// keeps them blocked; Serve() lets them come to its thread only once the
// handlers of FUSE are set. One that comes while empiricd starts waits for
// them, so it never kills empiricd with a mount left behind.
sigset_t Ending() {
    sigset_t signals;
    sigemptyset(&signals);
    sigaddset(&signals, SIGINT);
    sigaddset(&signals, SIGTERM);
    sigaddset(&signals, SIGHUP);
    return signals;
}

// Mounts the graph of `container`, read from the file `graph`, and the
// resources of the server of `info`, at `mountpoint` and serves them until
// the unmount or a signal; with -vvv FUSE logs every request. Returns the
// exit code.
int Serve(
    empiric::cmd::empiricd::Container& container,
    const std::string& graph,
    const empiric::tree::Info& info,
    const std::string& mountpoint
) {
    fuse_operations operations{};
    operations.init = empiric::cmd::empiricd::operations::Init;
    operations.getattr = empiric::cmd::empiricd::operations::GetAttr;
    operations.read = empiric::cmd::empiricd::operations::Read;
    operations.readdir = empiric::cmd::empiricd::operations::ReadDir;
    operations.create = empiric::cmd::empiricd::operations::Create;
    operations.open = empiric::cmd::empiricd::operations::Open;
    operations.write = empiric::cmd::empiricd::operations::Write;
    operations.truncate = empiric::cmd::empiricd::operations::Truncate;
    operations.flush = empiric::cmd::empiricd::operations::Flush;
    operations.fsync = empiric::cmd::empiricd::operations::FSync;
    operations.release = empiric::cmd::empiricd::operations::Release;
    operations.unlink = empiric::cmd::empiricd::operations::Unlink;
    operations.mkdir = empiric::cmd::empiricd::operations::MkDir;
    operations.rmdir = empiric::cmd::empiricd::operations::RmDir;
    operations.rename = empiric::cmd::empiricd::operations::Rename;
    operations.utimens = empiric::cmd::empiricd::operations::UTimeNs;
    // FUSE gets only the arguments made here from the options of empiricd.
    // The graph file is the source of the mount, and its type fuse.empiricd,
    // so that the table of mounts tells which are of empiricd (mounts.h).
    std::string names = "fsname=" + empiric::mounts::EscapeOption(empiric::mounts::Path(graph)) +
        ",subtype=empiricd";
    std::vector<char*> argv =
        {const_cast<char*>("empiricd"), const_cast<char*>("-o"), names.data()};
    if (empiric::log::Shown(empiric::log::Level::kDebug)) {
        argv.push_back(const_cast<char*>("-d"));
    }
    fuse_args args = FUSE_ARGS_INIT(static_cast<int>(argv.size()), argv.data());
    fuse* fuse = fuse_new(&args, &operations, sizeof(operations), &container);
    fuse_opt_free_args(&args);
    if (!fuse) {
        return 1; // FUSE has printed why
    }
    int code = 1;
    if (fuse_mount(fuse, mountpoint.c_str()) == 0) {
        empiric::log::Info(
            "mounted at " + mountpoint + ", server " + info.server + ", logdir " + info.logdir
        );
        fuse_session* session = fuse_get_session(fuse);
        if (fuse_set_signal_handlers(session) == 0) {
            // A signal that came before ends the loop at its start. The
            // threads of FUSE block them, so they come here.
            const sigset_t ending = Ending();
            pthread_sigmask(SIG_UNBLOCK, &ending, nullptr);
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

// Locks the graph to this empiricd, by a lock on its logdir, which it creates:
// a second empiricd on it would save its own copy over the edits of this one.
// Not on the graph file, which a save replaces. Held until the end, as its
// descriptor stays open. False, logged, if another empiricd holds it; a
// logdir that cannot be made, as in a directory only for reading, is only a
// warning: such a graph is not saved either.
bool LockGraph(const std::filesystem::path& logdir, const std::string& graph) {
    std::error_code error;
    std::filesystem::create_directories(logdir, error);
    const int fd = open(logdir.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
    if (fd < 0) {
        empiric::log::Warning(
            logdir.string() + ": " + std::strerror(errno) + "; the graph is not locked"
        );
        return true;
    }
    if (flock(fd, LOCK_EX | LOCK_NB) == 0) {
        return true;
    }
    close(fd);
    const std::string path = empiric::mounts::Path(graph);
    for (const empiric::mounts::Mount& mount : empiric::mounts::List()) {
        if (mount.graph == path) {
            empiric::log::Error(empiric::mounts::MountedAlready(mount));
            return false;
        }
    }
    empiric::log::Error(path + " is served by another empiricd already");
    return false;
}

} // namespace

int main(int argc, char* argv[]) {
    // Before any thread starts: see Ending().
    const sigset_t ending = Ending();
    pthread_sigmask(SIG_BLOCK, &ending, nullptr);
    // The command line, with no variables of the environment: what it says is
    // all there is. source and target are positional, as those of mount(8):
    // empiricd graph.pbtxt /mnt/graph.
    CLI::App app(
        "Run a runtime of TensorFlow in the foreground and expose it as a file system",
        "empiricd"
    );
    app.formatter(std::make_shared<empiric::cli11::Formatter>());
    // A flag says what it does; an option names its value. Both start with a
    // small letter and have no period, as in mount -h.
    app.set_help_flag("-h,--help", "Print this help and exit");
    // -V: TensorFlow as loaded, then empiric, as empiric -V.
    app.set_version_flag("-V,--version", empiric::version::Text, "Print the versions and exit");
    std::string graph;
    std::string mountpoint;
    std::string listen = "127.0.0.1:1561";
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
    app.add_flag(
           "-v,--verbose",
           verbosity,
           "Print more: -v WARNING, -vv INFO, -vvv DEBUG" // src/lib/log
    )
        ->default_str(""); // a count: its default 0 says nothing
    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& error) {
        // --help and --version come as errors with the code 0.
        if (error.get_exit_code() == static_cast<int>(CLI::ExitCodes::Success)) {
            return app.exit(error);
        }
        empiric::log::Setup("EMPIRICD", 0, empiric::log::Format::kDaemon);
        empiric::log::Error(error.what());
        return 2;
    }
    // Before TensorFlow logs anything.
    empiric::log::Setup("EMPIRICD", verbosity, empiric::log::Format::kDaemon);
    fuse_set_log_func(LogOfFuse);
    std::string address;
    empiric::endpoint::Endpoint endpoint;
    try {
        endpoint = empiric::endpoint::Parse(listen, {.host = "127.0.0.1", .port = 1561});
        address = empiric::cmd::empiricd::inner::daemon::At(empiric::endpoint::Text(endpoint));
    } catch (const std::invalid_argument& error) {
        empiric::log::Error(std::string("--listen: ") + error.what());
        return 2;
    }
    // Here, not by gRPC, whose error says neither who holds it nor what is free.
    if (!empiric::endpoint::Free(endpoint)) {
        empiric::log::Error("--listen: " + empiric::endpoint::InUse(endpoint));
        return 1;
    }

    // Next to the graph, the one place for it: a graph has a logdir, as a
    // mount has a graph.
    const std::filesystem::path events = empiric::mounts::Logdir(graph);
    if (!LockGraph(events, graph)) {
        return 1;
    }
    const empiric::tree::Info info{
        .server = "grpc://" + address,
        .logdir = events.string(),
    };
    // The graph for TensorBoard, at the load and after each save. It is not
    // the truth, the graph file is: an error of it is only a warning.
    empiric::events::GraphWriter board(events / empiric::events::kGraphRun);
    const auto write = [&board](const tensorflow::GraphDef& def) {
        try {
            board.Write(def);
        } catch (const std::exception& error) {
            empiric::log::Warning(std::string("the graph for TensorBoard: ") + error.what());
        }
    };

    // Lives until the unmount. The server is never freed: see tf/server.h.
    std::unique_ptr<empiric::cmd::empiricd::Container> container;
    try {
        container = std::make_unique<empiric::cmd::empiricd::Container>(graph, info, write);
        empiric::tf::StartServer(address);
    } catch (const std::exception& error) {
        empiric::log::Error(error.what());
        return 1;
    }
    const empiric::cmd::empiricd::inner::graph::Definition& definition = container->definition();
    empiric::log::Info("loaded " + graph);
    if (!definition.ReadOnly().empty()) {
        empiric::log::Warning("the graph is read-only: " + definition.ReadOnly());
    }
    definition.Read([&write](const empiric::definition::Graph& loaded) {
        write(empiric::definition::Persistent(loaded.def)); // as saved: no tmp/
    });
    // The dumps of Debugger V2 that the runs of empiric node run --debug
    // write on this server, to the disk each second.
    const empiric::tfdbg::Flusher dumps(events.string());
    return Serve(*container, graph, info, mountpoint);
}
