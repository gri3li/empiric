// empiric reference, or ref: the reference of TensorFlow, as empiric builds
// it in: the ops it knows. It needs no mount. Without a command, it prints its
// help.

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace empiric {

// The group: main() adds its commands to what it returns.
inline CLI::App& EmpiricReference(CLI::App& empiric) {
    CLI::App* group = empiric.add_subcommand(
        "reference",
        "the reference of TensorFlow: its ops, their inputs and attributes; no mount needed"
    );
    group->alias("ref");
    group->callback([group] {
        if (group->get_subcommands().empty()) {
            std::cout << group->help();
        }
    });
    return *group;
}

} // namespace empiric
