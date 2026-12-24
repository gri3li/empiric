// empiric node rm: removes node files as rm does, but tells why a node cannot
// go before it tries, and then removes none.
//
// docs/commands/node.md#node-rm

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
#include "inner/mounts/registry.h"
#include "inner/op/library_loader.h"

namespace empiric::cmd::empiric::handlers::node {

    inline CLI::App* Rm(CLI::App& node) {
        CLI::App* command = node.add_subcommand(
            "rm",
            "Remove node files, or say which nodes still take them as inputs"
        );
        const auto files = std::make_shared<std::vector<std::string>>();
        const auto recursive = std::make_shared<bool>(false);
        const auto dry_run = std::make_shared<bool>(false);
        command->add_flag(
            "-r,--recursive",
            *recursive,
            "Remove the nodes that take one as an input too, and theirs"
        );
        command->add_flag(
            "-n,--dry-run",
            *dry_run,
            "Print the files it would remove, remove nothing"
        );
        command
            ->add_option(
                "node",
                *files,
                "A node file of nodes/, or of library/<f>/nodes/, of a mount"
            )
            ->type_name("<node>")
            ->required();
        command->callback([files, recursive, dry_run] {
            const ::empiric::inner::definition::TextParser text_parser;
            const inner::node::RemovalOrderBuilder builder;
            const inner::client::Locator locator;
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::op::LibraryLoader library_loader;
            const inner::client::Reader mount_reader(text_parser, mounts, library_loader);
            const inner::client::PathFormatter paths;
            const inner::node::Remover remover(builder, locator, mount_reader, paths);

            remover.Remove(*files, {.recursive = *recursive, .dry_run = *dry_run});
        });

        return command;
    }

}
