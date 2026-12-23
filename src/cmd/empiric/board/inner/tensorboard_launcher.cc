#include "cmd/empiric/board/inner/tensorboard_launcher.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <stdexcept>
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

    const fs::path log = spawn::LogFile(settings.log, settings.graph, "tensorboard");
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
    const pid_t pid =
        launcher_.Launch({.name = "tensorboard", .argv = argv, .log = log, .wait = kWait}, [&at] {
            return endpoint::Answers(at);
        });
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
