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

#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/handlers/fn/inner/remover.h"
#include "cmd/empiric/handlers/fn/inner/writer.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/client/writer.h"
#include "cmd/empiric/inner/node/removal_order_builder.h"
#include "cmd/empiric/inner/node/remover.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "inner/definition/validator.h"

namespace empiric::cmd::empiric::handlers::fn {

inline CLI::App* Rm(CLI::App& group) {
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
        const ::empiric::inner::definition::Validator validator;
        const ::empiric::inner::definition::FunctionEditor function_editor(validator);
        const ::empiric::inner::definition::TextFormatter text_formatter;
        const ::empiric::inner::definition::TextParser text_parser;
        const inner::client::Locator locator;
        const inner::client::Reader mount_reader(text_parser);
        const inner::client::Writer mount_writer;
        const inner::client::PathFormatter paths;
        const Reader reader(paths);
        const Writer writer(mount_writer, text_formatter);
        const inner::node::RemovalOrderBuilder builder;
        const inner::node::Remover nodes(builder, locator, mount_reader, paths);
        const Remover
            remover(reader, writer, builder, nodes, locator, mount_reader, paths, function_editor);

        for (const std::string& name : *names) {
            remover.Remove(name, {.recursive = *recursive, .dry_run = *dry_run});
        }
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::fn
