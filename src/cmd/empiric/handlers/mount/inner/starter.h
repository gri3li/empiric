// A graph mounted, as empiric mount up does: the mount that is up already,
// left as it is, or a new one.

#pragma once

#include <optional>
#include <string>

#include "cmd/empiric/handlers/mount/inner/empiricd_launcher.h"
#include "inner/endpoint/endpoint.h"
#include "inner/log/logger.h"
#include "mounts/mounts.h"

namespace empiric::cmd::empiric::handlers::mount {

class Starter {
public:
    // What it takes must outlive it.
    Starter(const EmpiricdLauncher& launcher, const ::empiric::inner::log::Logger& logger)
        : launcher_(launcher)
        , logger_(logger) {}

    // The mount of the graph `graph` at `dir`, when it is up already, with a
    // note on stderr; none when nothing is mounted at `dir`. Throws
    // std::runtime_error when another graph is there, or its empiricd is gone.
    std::optional<mounts::Mount> AlreadyUp(const std::string& graph, const std::string& dir) const;

    // Mounts the graph `graph` at `dir`, launching empiricd at `at`; creates
    // `dir` with `mkdir`. Throws std::runtime_error when the graph is mounted
    // elsewhere, the port is in use, `dir` is no directory, or as Launch().
    mounts::Mount Start(
        const std::string& graph,
        const std::string& dir,
        const ::empiric::inner::endpoint::Endpoint& at,
        const EmpiricdLauncher::Settings& settings,
        bool mkdir
    ) const;

private:
    const EmpiricdLauncher& launcher_;
    const ::empiric::inner::log::Logger& logger_;
};

} // namespace empiric::cmd::empiric::handlers::mount
