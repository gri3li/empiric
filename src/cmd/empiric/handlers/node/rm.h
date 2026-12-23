// empiric node rm [-r] [--dry-run] <node>...: removes node files, as rm does,
// but tells why a node cannot go before it tries: a node that others take as
// an input, or colocate with (_class: "loc:@x"), stays, and the error names
// their files. --recursive removes those too, and theirs, each after the
// nodes that take it. Nothing is removed when one of the nodes cannot go.
// The nodes are of one area: nodes/, or the body of one function, where a
// node in the ret of the function stays as well: no node takes the ret.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>
#include <vector>

#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/node/removal_order_builder.h"
#include "cmd/empiric/inner/node/remover.h"
#include "inner/definition/text_parser.h"

namespace empiric::cmd::empiric::handlers::node {

inline CLI::App* Rm(CLI::App& node) {
    CLI::App* command = node.add_subcommand(
        "rm",
        "Remove node files, or say which nodes still take them as inputs"
    );
    // The values live as long as the command: its callback holds them.
    auto files = std::make_shared<std::vector<std::string>>();
    auto recursive = std::make_shared<bool>(false);
    auto dry_run = std::make_shared<bool>(false);
    command->add_flag(
        "-r,--recursive",
        *recursive,
        "Remove the nodes that take one as an input too, and theirs"
    );
    command->add_flag("-n,--dry-run", *dry_run, "Print the files it would remove, remove nothing");
    command
        ->add_option("node", *files, "A node file of nodes/, or of library/<f>/nodes/, of a mount")
        ->type_name("<node>")
        ->required();
    command->callback([files, recursive, dry_run] {
        const ::empiric::inner::definition::TextParser text_parser;
        const inner::node::RemovalOrderBuilder builder;
        const inner::client::Locator locator;
        const inner::client::Reader mount_reader(text_parser);
        const inner::client::PathFormatter paths;
        const inner::node::Remover remover(builder, locator, mount_reader, paths);

        remover.Remove(*files, {.recursive = *recursive, .dry_run = *dry_run});
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::node
