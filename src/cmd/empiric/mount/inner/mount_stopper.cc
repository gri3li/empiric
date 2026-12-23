#include "cmd/empiric/mount/inner/mount_stopper.h"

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

#include "mounts/mounts.h"

extern char** environ;

namespace empiric {
namespace {

// How long empiricd has to end after SIGTERM.
constexpr std::chrono::seconds kWait{10};

// The error of a busy mount: who holds it, and how to free it.
std::string Busy(const std::string& dir, const std::vector<mounts::Holder>& holders) {
    std::string text = dir + " is busy:";
    for (const mounts::Holder& holder : holders) {
        text += "\n  " + holder.name + " " + std::to_string(holder.pid) + ": " + holder.what;
    }
    return text + "\nhint: cd to a directory outside " + dir +
        " and close the files there, or empiric mount down --lazy " + dir;
}

// Unmounts `dir` with fusermount3 -u, as a user may, not only root; with -z
// if `lazy`.
void Unmount(const std::string& dir, bool lazy) {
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

} // namespace

void MountStopper::Stop(const std::string& name, bool lazy) const {
    const std::optional<mounts::Mount> mount = mounts::Resolve(name);
    if (!mount) {
        throw std::runtime_error(mounts::Path(name) + ": no mount of empiricd");
    }
    const std::string target = mount->dir;
    if (!lazy) {
        if (const std::vector<mounts::Holder> holders = mounts::Holders(target); !holders.empty()) {
            throw std::runtime_error(Busy(target, holders));
        }
    }
    const std::optional<pid_t> pid = mounts::Daemon(target);
    if (pid) {
        // SIGTERM: empiricd unmounts, then exits.
        if (kill(*pid, SIGTERM) != 0) {
            throw std::runtime_error(
                "empiricd " + std::to_string(*pid) + ": " + std::strerror(errno)
            );
        }
        const auto end = std::chrono::steady_clock::now() + kWait;
        while (mounts::Daemon(target) == pid) {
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
            colorizer_.Colorize(TextColorizer::Role::kValue, number).c_str()
        );
    }
    if (mounts::Find(target)) {
        Unmount(target, lazy);
        std::printf(
            "unmounted %s\n",
            colorizer_.Colorize(TextColorizer::Role::kValue, target).c_str()
        );
    }
}

} // namespace empiric
