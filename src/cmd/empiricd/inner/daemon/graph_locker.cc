#include "cmd/empiricd/inner/daemon/graph_locker.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <sys/file.h>
#include <system_error>
#include <unistd.h>

#include "inner/mounts/mount.h"

namespace empiric::cmd::empiricd::inner::daemon {

    bool GraphLocker::Lock(const std::filesystem::path& logdir, const std::string& graph) const {
        std::error_code error;
        std::filesystem::create_directories(logdir, error);
        const int fd = open(logdir.c_str(), O_RDONLY | O_DIRECTORY | O_CLOEXEC);
        if (fd < 0) {
            logger_.Warning(
                logdir.string() + ": " + std::strerror(errno) + "; the graph is not locked"
            );

            return true;
        }
        if (flock(fd, LOCK_EX | LOCK_NB) == 0) {
            return true;
        }
        close(fd);
        const std::string path = ::empiric::inner::mounts::Mount::Path(graph);
        for (const ::empiric::inner::mounts::Mount& mount : mounts_.List()) {
            if (mount.graph == path) {
                logger_.Error(mount.AlreadyMounted());

                return false;
            }
        }
        logger_.Error(path + " is served by another empiricd already");

        return false;
    }

}
