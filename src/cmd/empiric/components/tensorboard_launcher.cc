#include "cmd/empiric/components/tensorboard_launcher.h"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include "spawn/spawn.h"

namespace empiric {
namespace {

namespace fs = std::filesystem;

// --verbosity of TensorBoard, of absl.logging, for a level of spawn::kLevels.
std::string Verbosity(const std::string& level) {
    return level == "error" ? "-2" : level == "warning" ? "-1" : level == "info" ? "0" : "1";
}

// TF_CPP_MIN_LOG_LEVEL for a level of spawn::kLevels: the C++ of TensorFlow
// that TensorBoard loads, which absl does not tell.
std::string MinLogLevel(const std::string& level) {
    return level == "error" ? "2" : level == "warning" ? "1" : "0";
}

// A number as a person writes it, as --reload_interval and board show tell
// it: 5, 0.5.
std::string Number(double value) {
    std::ostringstream text;
    text << value;
    return text.str();
}

// How long TensorBoard has to answer: it loads TensorFlow first.
constexpr std::chrono::seconds kWait{120};

// tensorboard in PATH.
fs::path Program() {
    const char* path = std::getenv("PATH");
    const std::string dirs = path == nullptr ? "" : path;
    size_t start = 0;
    while (start <= dirs.size()) {
        const size_t end = std::min(dirs.find(':', start), dirs.size());
        const fs::path program = fs::path(dirs.substr(start, end - start)) / "tensorboard";
        if (access(program.c_str(), X_OK) == 0) {
            return program;
        }
        start = end + 1;
    }
    throw std::runtime_error("no tensorboard in PATH; pip install tensorboard");
}

} // namespace

boards::Board
TensorBoardLauncher::Launch(const endpoint::Endpoint& at, const Settings& settings) const {
    const fs::path program = Program();
    // Here: TensorBoard would only exit, and another process answer.
    if (!endpoint::Free(at)) {
        throw std::runtime_error(endpoint::InUse(at));
    }

    const fs::path file = spawn::LogFile(settings.log, settings.graph, "tensorboard");
    const int fd = open(file.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    if (fd < 0) {
        throw std::runtime_error(file.string() + ": " + std::strerror(errno));
    }
    const off_t offset = lseek(fd, 0, SEEK_END);
    std::vector<std::string> argv = {
        program.string(),
        "--logdir",
        settings.logdir,
        "--host",
        at.host,
        "--port",
        std::to_string(at.port),
        "--verbosity",
        Verbosity(settings.level),
        "--purge_orphaned_data",
        settings.purge ? "true" : "false",
        "--reload_interval",
        Number(settings.reload),
        // The tab of each board says which graph it shows.
        "--window_title",
        settings.title,
    };
    if (!settings.samples.empty()) {
        argv.insert(argv.end(), {"--samples_per_plugin", settings.samples});
    }
    // To TensorBoard, through the environment it inherits.
    setenv("TF_CPP_MIN_LOG_LEVEL", MinLogLevel(settings.level).c_str(), 1);
    pid_t pid = 0;
    try {
        pid = spawn::Spawn(argv, fd);
    } catch (...) {
        close(fd);
        throw;
    }
    close(fd);

    // Until it answers, or exits first. Nothing waits for it after: it
    // lives on, in its own session.
    const auto end = std::chrono::steady_clock::now() + kWait;
    while (!endpoint::Answers(at)) {
        int status = 0;
        if (waitpid(pid, &status, WNOHANG) == pid) {
            std::cerr << spawn::Tail(file, offset, pid);
            throw std::runtime_error(
                "tensorboard did not start, exit code " +
                std::to_string(WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status)) +
                "; log " + file.string()
            );
        }
        if (std::chrono::steady_clock::now() > end) {
            throw std::runtime_error(
                "tensorboard " + std::to_string(pid) + " did not answer in " +
                std::to_string(kWait.count()) + " s; log " + file.string()
            );
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(100));
    }
    return {
        .pid = pid,
        .logdir = settings.logdir,
        .port = at.port,
        .host = at.host,
        .samples = settings.samples,
        .purge = settings.purge ? "true" : "false",
        .reload = Number(settings.reload),
        .title = settings.title,
    };
}

} // namespace empiric
