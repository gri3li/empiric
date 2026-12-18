// empiric board: the processes of TensorBoard on this machine: start one on
// the logdir of a graph, stop one, see them. A board is named as a mount is,
// by the target or the source (src/lib/boards). Without a command, it prints
// its help.

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace empiric {

// The group: main() adds its commands to what it returns.
inline CLI::App& EmpiricBoard(CLI::App& empiric) {
    CLI::App* group = empiric.add_subcommand(
        "board",
        "the processes of TensorBoard on this machine: start one on the logdir of a graph"
    );
    group->callback([group] {
        if (group->get_subcommands().empty()) {
            std::cout << group->help();
        }
    });
    return *group;
}

} // namespace empiric
