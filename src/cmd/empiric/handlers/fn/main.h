// empiric fn: the functions of the library of a graph, as wholes; the nodes of
// a body are of empiric node.
//
// docs/commands/fn.md

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace empiric::cmd::empiric::handlers::fn {

inline CLI::App& Main(CLI::App& empiric) {
    CLI::App* group = empiric.add_subcommand(
        "fn",
        "Manage the functions of the library of a graph, library/ of a mount"
    );
    group->callback([group] {
        if (group->get_subcommands().empty()) {
            std::cout << group->help();
        }
    });
    return *group;
}

} // namespace empiric::cmd::empiric::handlers::fn
