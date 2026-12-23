// empiric tensor: tensors in files of .npy or .pb, such as node run --output
// x=@file writes them. It needs no mount. Without a command, it prints its
// help.

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace empiric::cmd::empiric::handlers::tensor {

// The group: main() adds its commands to what it returns.
inline CLI::App& Main(CLI::App& empiric) {
    CLI::App* group = empiric.add_subcommand(
        "tensor",
        "Compare tensors in files of .npy or .pb; no mount needed"
    );
    group->callback([group] {
        if (group->get_subcommands().empty()) {
            std::cout << group->help();
        }
    });
    return *group;
}

} // namespace empiric::cmd::empiric::handlers::tensor
