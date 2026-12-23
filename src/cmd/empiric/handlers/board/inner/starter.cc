#include "cmd/empiric/handlers/board/inner/starter.h"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>

#include "log/log.h"
#include "mounts/mounts.h"

namespace empiric::cmd::empiric::handlers::board {

boards::Board Starter::Start(
    const std::string& name,
    const endpoint::Endpoint& at,
    TensorBoardLauncher::Settings settings
) const {
    namespace fs = std::filesystem;
    settings.graph = boards::GraphOf(name);
    settings.logdir = mounts::Logdir(settings.graph);
    if (settings.title.empty()) {
        // The file of the graph, so a tab tells which graph it shows.
        settings.title = fs::path(settings.graph).filename().string();
    }
    for (const boards::Board& running : boards::List()) {
        if (running.logdir == settings.logdir) {
            log::Note(
                "tensorboard " + std::to_string(running.pid) + " shows " + settings.logdir +
                " already"
            );
            return running;
        }
    }
    // The graph exists, unmounted: a typo is not a new logdir.
    std::error_code error;
    if (!mounts::Resolve(name) && !fs::is_regular_file(name, error)) {
        throw std::runtime_error(mounts::Path(name) + ": no such graph, nor mount of empiricd");
    }
    fs::create_directories(settings.logdir);
    return launcher_.Launch(at, settings);
}

} // namespace empiric::cmd::empiric::handlers::board
