// empiric tensor: tensors in files of .npy or .pb.
//
// docs/commands/tensor.md

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace empiric::cmd::empiric::handlers::tensor {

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
