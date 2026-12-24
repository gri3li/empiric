#include "cmd/empiricd/inner/daemon/fuse_server.h"

#include <vector>

#include "inner/mounts/mount.h"

namespace empiric::cmd::empiricd::inner::daemon {

    int FuseServer::Serve(
        const fuse_operations& operations,
        void* data,
        const std::string& graph,
        const files::Info& info,
        const std::string& mountpoint
    ) const {
        // FUSE gets only the arguments made here from the options of empiricd.
        // The graph file is the source of the mount, and its type fuse.empiricd,
        // so that the table of mounts tells which are of empiricd (mounts.h).
        std::string names = "fsname=" + EscapeOption(::empiric::inner::mounts::Mount::Path(graph)) +
            ",subtype=empiricd";
        std::vector<char*> argv =
            {const_cast<char*>("empiricd"), const_cast<char*>("-o"), names.data()};
        if (logger_.Shown(::empiric::inner::log::Logger::Level::kDebug)) {
            argv.push_back(const_cast<char*>("-d"));
        }
        fuse_args args = FUSE_ARGS_INIT(static_cast<int>(argv.size()), argv.data());
        fuse* fuse = fuse_new(&args, &operations, sizeof(operations), data);
        fuse_opt_free_args(&args);
        if (!fuse) {
            return 1; // FUSE has printed why
        }
        int code = 1;
        if (fuse_mount(fuse, mountpoint.c_str()) == 0) {
            logger_.Info(
                "mounted at " + mountpoint + ", server " + info.server + ", logdir " + info.logdir
            );
            fuse_session* session = fuse_get_session(fuse);
            if (fuse_set_signal_handlers(session) == 0) {
                // A signal that came before ends the loop at its start. The
                // threads of FUSE block them, so they come here.
                gate_.Unblock();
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

    std::string FuseServer::EscapeOption(const std::string& value) {
        std::string text;
        for (const char c : value) {
            if (c == ',' || c == '\\') {
                text += '\\';
            }
            text += c;
        }

        return text;
    }

}
