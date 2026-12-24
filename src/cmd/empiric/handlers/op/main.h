// empiric op: the ops of TensorFlow that empiric builds in.
//
// docs/commands/op.md

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>

namespace empiric::cmd::empiric::handlers::op {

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

}
