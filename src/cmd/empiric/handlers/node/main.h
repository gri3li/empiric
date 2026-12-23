// empiric node: the commands on a node file of a mount, for what files alone
// do not give: the nodes around it, a run. Without a command, it prints
// its help.

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace empiric::cmd::empiric::handlers::node {

// The group: main() adds its commands to what it returns.
inline CLI::App& Main(CLI::App& empiric) {
    CLI::App* group = empiric.add_subcommand(
        "node",
        "Work with the node files of a mount, such as nodes/y.pbtxt"
    );
    group->callback([group] {
        if (group->get_subcommands().empty()) {
            std::cout << group->help();
        }
    });
    return *group;
}

} // namespace empiric::cmd::empiric::handlers::node
