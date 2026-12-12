// tfvfsd: a graph as a read-only file system, a directory per node, and a
// server of TensorFlow for it. The layout of the tree is in tree.h, the
// options in settings.cc (tfvfsd --help).
//
// It runs in the foreground, from the start to the end:
// settings → graph → server → mount → the loop of FUSE → unmount.
// SIGINT, SIGTERM, SIGHUP or fusermount3 -u <dir> end the loop.
//
// The GraphDef is the only source of truth: the operations of FUSE, in
// operations/, get it in the state as private_data and make the tree from it
// on demand.

#include <csignal>
#include <cstdio>
#include <exception>
#include <vector>

#include "cli/cli.h"
#include "fuse_api.h"
#include "graph/graph.h"
#include "operations/getattr.h"
#include "operations/read.h"
#include "operations/readdir.h"
#include "operations/readlink.h"
#include "server.h"
#include "settings.h"
#include "state.h"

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
    struct Restore {
        sigset_t* old;
        ~Restore() { pthread_sigmask(SIG_SETMASK, old, nullptr); }
    } restore{&old};
    return tfvfs::StartServer(port);
}

// Mounts the graph of `state` and serves it until the unmount or a signal.
// Returns the exit code.
int Mount(tfvfs::State& state, const tfvfs::Settings& settings) {
    fuse_operations operations{};
    operations.getattr = tfvfs::GetAttr;
    operations.readlink = tfvfs::ReadLink;
    operations.read = tfvfs::Read;
    operations.readdir = tfvfs::ReadDir;

    // FUSE gets only the arguments made here from the settings.
    std::vector<char*> argv = {const_cast<char*>("tfvfsd")};
    if (settings.debug) {
        argv.push_back(const_cast<char*>("-d"));
    }
    fuse_args args = FUSE_ARGS_INIT(static_cast<int>(argv.size()), argv.data());
    fuse* fuse = fuse_new(&args, &operations, sizeof(operations), &state);
    fuse_opt_free_args(&args);
    if (!fuse) {
        return 1; // FUSE has printed why
    }
    int code = 1;
    if (fuse_mount(fuse, settings.mountpoint.c_str()) == 0) {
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
    tfvfs::Settings settings;
    try {
        if (!tfvfs::ParseSettings(argc, argv, settings)) {
            return 0;
        }
    } catch (const tfvfs::cli::Error& error) {
        std::fprintf(stderr, "tfvfsd: %s\n", error.what());
        return 2;
    }
    // Lives until the unmount.
    tfvfs::State state;
    try {
        // The messages of TensorFlow name the file.
        state.def = tfvfs::LoadGraph(settings.graph);
        tfvfs::Reindex(state);
        state.server = StartServerWithoutSignals(settings.port);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "tfvfsd: %s\n", error.what());
        return 1;
    }
    return Mount(state, settings);
}
