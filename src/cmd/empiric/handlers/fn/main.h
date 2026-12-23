// empiric fn: the functions of the library of a graph, as wholes: list, show,
// make, change, rename, remove. The nodes of a body are of empiric node, by
// their files, library/<f>/nodes/. A function is named by its name in the
// mount of the current directory, or by its path, library/<f>. Without a
// command, it prints its help.

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace empiric::cmd::empiric::handlers::fn {

// The group: main() adds its commands to what it returns.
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
