// empiric op ls [-a] [-k]: the ops of TensorFlow, one per line, by
// name, as `name<TAB>summary`, the summary when TensorFlow has one. Made for
// pipes, so it has no filter of its own:
//
//   empiric op ls | grep -i matmul
//   empiric op ls | cut -f1
//
// The internal ops, _Send and the like, are left out unless --all.
// --kernel keeps the ops that a server of empiricd runs: those with a kernel
// for CPU.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>

#include "cmd/empiric/handlers/op/inner/list_printer.h"
#include "inner/op/registry.h"

namespace empiric::cmd::empiric::handlers::op {

inline CLI::App* Ls(CLI::App& group) {
    CLI::App* command =
        group.add_subcommand("ls", "List the ops of TensorFlow, one per line: name<TAB>summary");
    // The values live as long as the command: its callback holds them.
    auto all = std::make_shared<bool>(false);
    auto kernel = std::make_shared<bool>(false);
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

} // namespace empiric::cmd::empiric::handlers::op
