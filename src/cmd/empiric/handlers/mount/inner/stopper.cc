#include "cmd/empiric/handlers/mount/inner/stopper.h"

#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <optional>
#include <spawn.h>
#include <stdexcept>
#include <string>
#include <sys/wait.h>
#include <thread>
#include <vector>

#include "inner/mounts/mount.h"

extern char** environ;

namespace empiric::cmd::empiric::handlers::mount {

    void Stopper::Stop(const std::string& name, bool lazy) const {
        const std::optional<::empiric::inner::mounts::Mount> mount = mounts_.Resolve(name);
        if (!mount) {
            throw std::runtime_error(
                ::empiric::inner::mounts::Mount::Path(name) + ": no mount of empiricd"
            );
        }
        const std::string target = mount->dir;
        if (!lazy) {
            const std::vector<::empiric::inner::mounts::Holder> holders = processes_.Holders(
                target
            );
            if (!holders.empty()) {
                throw std::runtime_error(Busy(target, holders));
            }
        }
        const std::optional<pid_t> pid = processes_.Daemon(target);
        if (pid) {
            // SIGTERM: empiricd unmounts, then exits.
            if (kill(*pid, SIGTERM) != 0) {
                throw std::runtime_error(
                    "empiricd " + std::to_string(*pid) + ": " + std::strerror(errno)
                );
            }
            const auto end = std::chrono::steady_clock::now() + kWait;
            while (processes_.Daemon(target) == pid) {
                if (std::chrono::steady_clock::now() > end) {
                    throw std::runtime_error(
                        "empiricd " + std::to_string(*pid) + " did not end in " +
                        std::to_string(kWait.count()) + " s"
                    );
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            const std::string number = std::to_string(*pid);
            std::printf(
                "empiricd %s stopped\n",
                colorizer_.Colorize(::empiric::inner::text::Colorizer::Role::kValue, number).c_str()
            );
        }
        if (mounts_.Find(target)) {
            Unmount(target, lazy);
            std::printf(
                "unmounted %s\n",
                colorizer_.Colorize(::empiric::inner::text::Colorizer::Role::kValue, target).c_str()
            );
        }
    }

    std::string Stopper::Busy(
        const std::string& dir,
        const std::vector<::empiric::inner::mounts::Holder>& holders
    ) {
        std::string text = dir + " is busy:";
        for (const ::empiric::inner::mounts::Holder& holder : holders) {
            text += "\n  " + holder.name + " " + std::to_string(holder.pid) + ": " + holder.what;
        }

        return text + "\nhint: cd to a directory outside " + dir +
            " and close the files there, or empiric mount down --lazy " + dir;
    }

    void Stopper::Unmount(const std::string& dir, bool lazy) {
        std::vector<const char*> argv = {"fusermount3", "-u"};
        if (lazy) {
            argv.push_back("-z");
        }
        argv.push_back(dir.c_str());
        argv.push_back(nullptr);
        pid_t pid = 0;
        const int error =
            posix_spawnp(&pid, argv[0], nullptr, nullptr, const_cast<char**>(argv.data()), environ);
        if (error != 0) {
            throw std::runtime_error(std::string("fusermount3: ") + std::strerror(error));
        }
        int status = 0;
        waitpid(pid, &status, 0);
        if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
            throw std::runtime_error(dir + ": fusermount3 -u did not unmount it");
        }
    }

}
