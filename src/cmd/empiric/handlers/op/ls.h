// empiric op ls: the ops of TensorFlow. It has no filter of its own: it is made
// for pipes.
//
// docs/commands/op.md#op-ls

#pragma once

#include <CLI/CLI.hpp>
#include <memory>

#include "cmd/empiric/handlers/op/inner/list_printer.h"
#include "inner/op/registry.h"

namespace empiric::cmd::empiric::handlers::op {

    inline CLI::App* Ls(CLI::App& group) {
        CLI::App* command = group.add_subcommand(
            "ls",
            "List the ops of TensorFlow, one per line: name<TAB>summary"
        );
        const auto all = std::make_shared<bool>(false);
        const auto kernel = std::make_shared<bool>(false);
        command->add_flag("-a,--all", *all, "List the internal ops too, those of _, such as _Send");
        command->add_flag(
            "-k,--kernel",
            *kernel,
            "List only the ops a server of empiricd runs: those with a kernel for CPU"
        );
        command->callback([all, kernel] {
            const ::empiric::inner::op::Registry registry;
            const ListPrinter printer(registry);

            printer.Print({.internal = *all, .kernel_only = *kernel});
        });

        return command;
    }

}
