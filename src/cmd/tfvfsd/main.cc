// tfvfsd: a graph as a file system, a file per node, and a server of
// TensorFlow for it. The layout of the tree is in layout/layout.h, the options
// in settings.cc (tfvfsd --help).
//
// It runs in the foreground, from the start to the end:
// settings → graph → server → compiled graph → mount → the loop of FUSE →
// unmount.
// SIGINT, SIGTERM, SIGHUP or fusermount3 -u <dir> end the loop.
//
// The GraphDef is the only source of truth: it is in the model (model.h), which
// the operations of FUSE, in operations/, get in the mount (mount.h) as
// private_data; they make the tree from it on demand. Every change goes through the model, which has
// TensorFlow check it and saves the graph to its file.

#include <csignal>
#include <cstdio>
#include <exception>
#include <memory>
#include <string>
#include <vector>

#include "fuse_api.h"
#include "model.h"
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
#include "settings.h"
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
        server = tfvfs::tf::StartServer(port);
    } catch (...) {
        pthread_sigmask(SIG_SETMASK, &old, nullptr);
        throw;
    }
    pthread_sigmask(SIG_SETMASK, &old, nullptr);
    return server;
}

// Mounts the graph of `model` and serves it until the unmount or a signal.
// Returns the exit code.
int Serve(tfvfs::Model& model, const tfvfs::Settings& settings) {
    fuse_operations operations{};
    operations.init = tfvfs::Init;
    operations.getattr = tfvfs::GetAttr;
    operations.read = tfvfs::Read;
    operations.readdir = tfvfs::ReadDir;
    operations.create = tfvfs::Create;
    operations.open = tfvfs::Open;
    operations.write = tfvfs::Write;
    operations.truncate = tfvfs::Truncate;
    operations.flush = tfvfs::Flush;
    operations.fsync = tfvfs::FSync;
    operations.release = tfvfs::Release;
    operations.unlink = tfvfs::Unlink;
    operations.mkdir = tfvfs::MkDir;
    operations.rmdir = tfvfs::RmDir;
    operations.rename = tfvfs::Rename;
    operations.utimens = tfvfs::UTimeNs;
    tfvfs::Mount mount(model);

    // FUSE gets only the arguments made here from the settings.
    std::vector<char*> argv = {const_cast<char*>("tfvfsd")};
    if (settings.debug) {
        argv.push_back(const_cast<char*>("-d"));
    }
    fuse_args args = FUSE_ARGS_INIT(static_cast<int>(argv.size()), argv.data());
    fuse* fuse = fuse_new(&args, &operations, sizeof(operations), &mount);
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
    } catch (const tfvfs::SettingsError& error) {
        std::fprintf(stderr, "tfvfsd: %s\n", error.what());
        return 2;
    }
    // Lives until the unmount. The server is never freed: see tf/server.h.
    std::unique_ptr<tfvfs::Model> model;
    try {
        model = std::make_unique<tfvfs::Model>(settings.graph);
        StartServerWithoutSignals(settings.port);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "tfvfsd: %s\n", error.what());
        return 1;
    }
    // The session runs on the server, so it shares variables with its clients.
    const std::string why = model->Compile("grpc://localhost:" + std::to_string(settings.port));
    if (!why.empty()) {
        std::fprintf(stderr, "tfvfsd: the graph is read-only: %s\n", why.c_str());
    }
    return Serve(*model, settings);
}
