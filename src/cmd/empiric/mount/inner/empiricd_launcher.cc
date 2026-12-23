#include "cmd/empiric/mount/inner/empiricd_launcher.h"

#include <filesystem>
#include <optional>
#include <stdexcept>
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
    const fs::path log = spawn::LogFile(settings.log, source, "empiricd");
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
    // Ready once the graph is mounted.
    mounts::Mount mounted;
    launcher_.Launch({.name = "empiricd", .argv = argv, .log = log}, [&] {
        const std::optional<mounts::Mount> found = mounts::Find(target);
        if (found) {
            mounted = *found;
        }
        return found.has_value();
    });
    return mounted;
}

} // namespace empiric
