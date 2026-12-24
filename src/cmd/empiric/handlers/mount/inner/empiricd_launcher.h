// empiricd as a process: started in the background, in a session of its own,
// with its output in a log, and waited for until the graph is mounted.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/inner/process/launcher.h"
#include "inner/endpoint/endpoint.h"
#include "inner/mounts/mount.h"
#include "inner/mounts/registry.h"

namespace empiric::cmd::empiric::handlers::mount {

    class EmpiricdLauncher {
      public:
        // What it takes must outlive it.
        EmpiricdLauncher(
            const inner::process::Launcher& launcher,
            const ::empiric::inner::mounts::Registry& mounts
        )
            : launcher_(launcher)
            , mounts_(mounts) {}

        // What empiricd is started with.
        struct Settings {
            std::string log{}; // the log file, "" for <graph>.logs/empiricd.log
            std::string level; // of inner::process::Launcher::kLevels: what it writes
            std::vector<std::string> op_libraries{}; // --op-library of empiricd
        };

        // Starts the empiricd next to this program, which mounts the graph
        // `source` at `target` and listens at `at`, and returns the mount once it
        // is there. Throws std::runtime_error when there is no empiricd, or it
        // exits first, then with what it wrote on stderr.
        ::empiric::inner::mounts::Mount Launch(
            const std::string& source,
            const std::string& target,
            const ::empiric::inner::endpoint::Endpoint& at,
            const Settings& settings
        ) const;

      private:
        // The -v of empiricd for a level of inner::process::Launcher::kLevels, as its levels: none,
        // -v, -vv, -vvv; "" for error.
        static std::string Verbose(const std::string& level);

        // The empiricd next to this empiric.
        static std::filesystem::path Daemon();

        const inner::process::Launcher& launcher_;
        const ::empiric::inner::mounts::Registry& mounts_;
    };

}
