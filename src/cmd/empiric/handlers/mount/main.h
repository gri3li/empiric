// empiric mount: the mounts of empiricd on this machine: start one, stop one,
// see them. Without a command, it prints its help.

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace empiric::cmd::empiric::handlers::mount {

// The group: main() adds its commands to what it returns.
inline CLI::App& Main(CLI::App& empiric) {
    CLI::App* group = empiric.add_subcommand(
        "mount",
        "Manage the mounts of empiricd: a graph at a directory, with its server"
    );
    group->callback([group] {
        if (group->get_subcommands().empty()) {
            std::cout << group->help();
        }
    });
    return *group;
}

} // namespace empiric::cmd::empiric::handlers::mount
