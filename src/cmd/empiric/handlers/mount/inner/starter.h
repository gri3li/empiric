// A graph mounted, as empiric mount up does: the mount that is up already,
// left as it is, or a new one.

#pragma once

#include <optional>
#include <string>

#include "cmd/empiric/handlers/mount/inner/empiricd_launcher.h"
#include "endpoint/endpoint.h"
#include "mounts/mounts.h"

namespace empiric::cmd::empiric::handlers::mount {

class Starter {
public:
    // `launcher` must outlive the starter.
    explicit Starter(const EmpiricdLauncher& launcher)
        : launcher_(launcher) {}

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
        const endpoint::Endpoint& at,
        const EmpiricdLauncher::Settings& settings,
        bool mkdir
    ) const;

private:
    const EmpiricdLauncher& launcher_;
};

} // namespace empiric::cmd::empiric::handlers::mount
