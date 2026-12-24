#include "cmd/empiric/handlers/board/inner/starter.h"

#include <filesystem>
#include <stdexcept>
#include <string>
#include <system_error>

#include "inner/mounts/mount.h"

namespace empiric::cmd::empiric::handlers::board {

    Board Starter::Start(
        const std::string& name,
        const ::empiric::inner::endpoint::Endpoint& at,
        TensorBoardLauncher::Settings settings
    ) const {
        namespace fs = std::filesystem;
        settings.graph = graphs_.Of(name);
        settings.logdir = ::empiric::inner::mounts::Mount::Logdir(settings.graph);
        if (settings.title.empty()) {
            // The file of the graph, so a tab tells which graph it shows.
            settings.title = fs::path(settings.graph).filename().string();
        }
        for (const Board& running : registry_.List()) {
            if (running.logdir == settings.logdir) {
                logger_.Note(
                    "tensorboard " + std::to_string(running.pid) + " shows " + settings.logdir +
                    " already"
                );

                return running;
            }
        }
        // The graph exists, unmounted: a typo is not a new logdir.
        std::error_code error;
        if (!mounts_.Resolve(name) && !fs::is_regular_file(name, error)) {
            throw std::runtime_error(
                ::empiric::inner::mounts::Mount::Path(name) +
                ": no such graph, nor mount of empiricd"
            );
        }
        fs::create_directories(settings.logdir);

        return launcher_.Launch(at, settings);
    }

}
