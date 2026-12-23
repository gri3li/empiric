// empiric op: the ops of TensorFlow, as empiric builds them in: the ops it
// knows. It needs no mount. Without a command, it prints its help.

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace empiric::cmd::empiric::handlers::op {

// The group: main() adds its commands to what it returns.
inline CLI::App& Main(CLI::App& empiric) {
    CLI::App* group = empiric.add_subcommand(
        "op",
        "Show the ops of TensorFlow, their inputs and attributes; no mount needed"
    );
    group->callback([group] {
        if (group->get_subcommands().empty()) {
            std::cout << group->help();
        }
    });
    return *group;
}

} // namespace empiric::cmd::empiric::handlers::op
