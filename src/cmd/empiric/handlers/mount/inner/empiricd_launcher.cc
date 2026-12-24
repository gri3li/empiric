#include "cmd/empiric/handlers/mount/inner/empiricd_launcher.h"

#include <filesystem>
#include <optional>
#include <stdexcept>
#include <vector>

#include "cmd/empiric/inner/process/launcher.h"
#include "inner/mounts/mount.h"

namespace empiric::cmd::empiric::handlers::mount {

    ::empiric::inner::mounts::Mount EmpiricdLauncher::Launch(
        const std::string& source,
        const std::string& target,
        const ::empiric::inner::endpoint::Endpoint& at,
        const Settings& settings
    ) const {
        const std::filesystem::path log = launcher_.LogFile(settings.log, source, "empiricd");
        std::vector<std::string> argv = {
            Daemon().string(),
            source,
            target,
            "--listen",
            at.Text(),
        };
        if (const std::string verbose = Verbose(settings.level); !verbose.empty()) {
            argv.push_back(verbose);
        }
        for (const std::string& library : settings.op_libraries) {
            argv.insert(argv.end(), {"--op-library", library});
        }
        // Ready once the graph is mounted.
        ::empiric::inner::mounts::Mount mounted;
        launcher_.Launch({.name = "empiricd", .argv = argv, .log = log}, [&] {
            const std::optional<::empiric::inner::mounts::Mount> found = mounts_.Find(target);
            if (found) {
                mounted = *found;
            }

            return found.has_value();
        });

        return mounted;
    }

    std::string EmpiricdLauncher::Verbose(const std::string& level) {
        for (size_t i = 1; i < inner::process::Launcher::kLevels.size(); ++i) {
            if (inner::process::Launcher::kLevels[i] == level) {
                return "-" + std::string(i, 'v');
            }
        }

        return "";
    }

    std::filesystem::path EmpiricdLauncher::Daemon() {
        const std::filesystem::path daemon =
            std::filesystem::read_symlink("/proc/self/exe").parent_path() / "empiricd";
        if (!std::filesystem::exists(daemon)) {
            throw std::runtime_error(daemon.string() + ": no empiricd next to empiric");
        }

        return daemon;
    }

}
