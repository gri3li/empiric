// empiric fn rm [-r] [--dry-run] <function>...: removes functions with their
// bodies, which rm -r of their directories cannot do: the nodes of a body go
// in an order where each goes after those that take it, and a node in the
// ret goes once the outputs are dropped. A function that a node calls stays,
// and the error names their files; --recursive removes those too, as empiric
// node rm -r does. A gradient of the library is changed in graph.pbtxt only.
// --dry-run prints the files that would go, in order.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>
#include <vector>

#include "cmd/empiric/components/function_reader.h"
#include "cmd/empiric/components/function_remover.h"
#include "cmd/empiric/components/function_writer.h"
#include "cmd/empiric/components/node_order_builder.h"
#include "cmd/empiric/components/node_remover.h"
#include "empiric_fn.h"

namespace empiric {

inline CLI::App* EmpiricFnRm(CLI::App& group) {
    CLI::App* command = group.add_subcommand(
        "rm",
        "Remove functions with their bodies, or say which nodes still call them"
    );
    auto names = std::make_shared<std::vector<std::string>>();
    auto recursive = std::make_shared<bool>(false);
    auto dry_run = std::make_shared<bool>(false);
    command
        ->add_flag("-r,--recursive", *recursive, "Remove the nodes that call one too, and theirs");
    command->add_flag("-n,--dry-run", *dry_run, "Print the files it would remove, remove nothing");
    command->add_option("function", *names, "A function, such as SquareOf or library/SquareOf")
        ->type_name("<function>")
        ->required();
    command->callback([names, recursive, dry_run] {
        const FunctionReader reader;
        const FunctionWriter writer;
        const NodeOrderBuilder builder;
        const NodeRemover nodes(builder);
        const FunctionRemover remover(reader, writer, builder, nodes);

        for (const std::string& name : *names) {
            remover.Remove(name, {.recursive = *recursive, .dry_run = *dry_run});
        }
    });
    return command;
}

} // namespace empiric
