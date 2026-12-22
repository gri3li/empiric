#include "cmd/empiric/components/empiricd_launcher.h"

#include <cerrno>
#include <chrono>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <optional>
#include <stdexcept>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include "spawn/spawn.h"

namespace empiric {
namespace {

namespace fs = std::filesystem;

// The -v of empiricd for a level of spawn::kLevels, as its levels: none,
// -v, -vv, -vvv; "" for error.
std::string Verbose(const std::string& level) {
    for (size_t i = 1; i < spawn::kLevels.size(); ++i) {
        if (spawn::kLevels[i] == level) {
            return "-" + std::string(i, 'v');
        }
    }
    return "";
}

// The empiricd next to this empiric.
fs::path Daemon() {
    const fs::path daemon = fs::read_symlink("/proc/self/exe").parent_path() / "empiricd";
    if (!fs::exists(daemon)) {
        throw std::runtime_error(daemon.string() + ": no empiricd next to empiric");
    }
    return daemon;
}

} // namespace

mounts::Mount EmpiricdLauncher::Launch(
    const std::string& source,
    const std::string& target,
    const endpoint::Endpoint& at,
    const Settings& settings
) const {
    const fs::path file = spawn::LogFile(settings.log, source, "empiricd");
    const int fd = open(file.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    if (fd < 0) {
        throw std::runtime_error(file.string() + ": " + std::strerror(errno));
    }
    const off_t offset = lseek(fd, 0, SEEK_END);
    std::vector<std::string> argv = {
        Daemon().string(),
        source,
        target,
        "--listen",
        endpoint::Text(at),
    };
    if (const std::string verbose = Verbose(settings.level); !verbose.empty()) {
        argv.push_back(verbose);
    }
    pid_t pid = 0;
    try {
        pid = spawn::Spawn(argv, fd);
    } catch (...) {
        close(fd);
        throw;
    }
    close(fd);

    // Until the graph is mounted, or empiricd exits first. Nothing waits
    // for it after: it lives on, in its own session.
    std::optional<mounts::Mount> mount;
    while (!(mount = mounts::Find(target))) {
        int status = 0;
        if (waitpid(pid, &status, WNOHANG) == pid) {
            std::cerr << spawn::Tail(file, offset, pid);
            throw std::runtime_error(
                "empiricd did not start, exit code " +
                std::to_string(WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status)) +
                "; log " + file.string()
            );
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    return *mount;
}

} // namespace empiric
