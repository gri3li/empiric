#include "cmd/empiric/handlers/board/inner/tensorboard_launcher.h"

#include <algorithm>
#include <chrono>
#include <cstdlib>
#include <filesystem>
#include <sstream>
#include <stdexcept>
#include <unistd.h>
#include <vector>

#include "cmd/empiric/inner/process/launcher.h"

namespace empiric::cmd::empiric::handlers::board {

    Board TensorBoardLauncher::Launch(
        const ::empiric::inner::endpoint::Endpoint& at,
        const Settings& settings
    ) const {
        const std::filesystem::path program = Program();
        // Here: TensorBoard would only exit, and another process answer.
        if (!at.Free()) {
            throw std::runtime_error(at.InUse());
        }

        const std::filesystem::path log = launcher_.LogFile(
            settings.log,
            settings.graph,
            "tensorboard"
        );
        std::vector<std::string> argv = {
            program.string(),
            "--logdir",
            settings.logdir,
            "--host",
            at.host,
            "--port",
            std::to_string(at.port),
            "--verbosity",
            // Of absl.logging.
            settings.level == "error"         ? "-2"
                : settings.level == "warning" ? "-1"
                : settings.level == "info"    ? "0"
                                              : "1",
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
        // It is of the C++ of TensorFlow that TensorBoard loads, which absl does
        // not tell.
        const char* min_log = settings.level == "error" ? "2"
            : settings.level == "warning"               ? "1"
                                                        : "0";
        setenv("TF_CPP_MIN_LOG_LEVEL", min_log, 1);
        const pid_t pid = launcher_.Launch(
            {.name = "tensorboard", .argv = argv, .log = log, .wait = kWait},
            [&at] { return at.Answers(); }
        );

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

    std::string TensorBoardLauncher::Number(double value) {
        std::ostringstream text;
        text << value;

        return text.str();
    }

    std::filesystem::path TensorBoardLauncher::Program() {
        const char* path = std::getenv("PATH");
        const std::string dirs = path == nullptr ? "" : path;
        size_t start = 0;
        while (start <= dirs.size()) {
            const size_t end = std::min(dirs.find(':', start), dirs.size());
            const std::filesystem::path dir = dirs.substr(start, end - start);
            const std::filesystem::path program = dir / "tensorboard";
            if (access(program.c_str(), X_OK) == 0) {
                return program;
            }
            start = end + 1;
        }
        throw std::runtime_error("no tensorboard in PATH; pip install tensorboard");
    }

}
