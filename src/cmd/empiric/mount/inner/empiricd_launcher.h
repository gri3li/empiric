// empiricd as a process: started in the background, in a session of its own,
// with its output in a log, and waited for until the graph is mounted.

#pragma once

#include <string>

#include "components/process_launcher.h"
#include "endpoint/endpoint.h"
#include "mounts/mounts.h"

namespace empiric {

class EmpiricdLauncher {
public:
    // `launcher` must outlive this one.
    explicit EmpiricdLauncher(const ProcessLauncher& launcher)
        : launcher_(launcher) {}

    // What empiricd is started with.
    struct Settings {
        std::string log{}; // the log file, "" for <graph>.logs/empiricd.log
        std::string level; // of spawn::kLevels: what it writes
    };

    // Starts the empiricd next to this program, which mounts the graph
    // `source` at `target` and listens at `at`, and returns the mount once it
    // is there. Throws std::runtime_error when there is no empiricd, or it
    // exits first, then with what it wrote on stderr.
    mounts::Mount Launch(
        const std::string& source,
        const std::string& target,
        const endpoint::Endpoint& at,
        const Settings& settings
    ) const;

private:
    const ProcessLauncher& launcher_;
};

} // namespace empiric
