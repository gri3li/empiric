// empiric mount: the mounts of empiricd on this machine: start one, stop one,
// see them. Without a command, it prints its help.

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace empiric {

// The group: main() adds its commands to what it returns.
inline CLI::App& EmpiricMount(CLI::App& empiric) {
    CLI::App* group = empiric.add_subcommand(
        "mount",
        "the mounts of empiricd on this machine: a graph at a directory, with its server"
    );
    group->callback([group] {
        if (group->get_subcommands().empty()) {
            std::cout << group->help();
        }
    });
    return *group;
}

} // namespace empiric
