// empiric node mk: a new node file, checked before anything is written.
//
// docs/commands/node.md#node-mk

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/area_extractor.h"
#include "cmd/empiric/handlers/node/inner/comment_option.h"
#include "cmd/empiric/handlers/node/inner/editor.h"
#include "cmd/empiric/handlers/node/inner/maker.h"
#include "cmd/empiric/handlers/node/inner/output_formatter.h"
#include "cmd/empiric/handlers/node/inner/put_checker.h"
#include "cmd/empiric/handlers/node/inner/reader.h"
#include "cmd/empiric/handlers/node/inner/writer.h"
#include "cmd/empiric/inner/attr/body_builder.h"
#include "cmd/empiric/inner/attr/converter.h"
#include "cmd/empiric/inner/attr/editor.h"
#include "cmd/empiric/inner/attr/op_def_reader.h"
#include "cmd/empiric/inner/attr/parser.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/client/writer.h"
#include "cmd/empiric/inner/graph/checker.h"
#include "cmd/empiric/inner/graph/edit_checker.h"
#include "cmd/empiric/inner/graph/part_extractor.h"
#include "inner/definition/completer.h"
#include "inner/definition/function_checker.h"
#include "inner/definition/node_checker.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "inner/definition/validator.h"
#include "inner/log/logger.h"
#include "inner/mounts/registry.h"
#include "inner/op/library_loader.h"
#include "inner/op/registry.h"
#include "inner/tensor/parser.h"

namespace empiric::cmd::empiric::handlers::node {

    inline CLI::App* Mk(CLI::App& node, const ::empiric::inner::log::Logger& logger) {
        CLI::App* command = node.add_subcommand(
            "mk",
            "Make a node file from its op, inputs and attributes, checked before it is written"
        );
        const auto file = std::make_shared<std::string>();
        const auto op = std::make_shared<std::string>();
        const auto inputs = std::make_shared<std::vector<std::string>>();
        const auto attrs = std::make_shared<std::vector<std::string>>();
        const auto device = std::make_shared<std::string>();
        const auto comment = std::make_shared<std::vector<std::string>>();
        const auto dry_run = std::make_shared<bool>(false);
        const auto mkdir = std::make_shared<bool>(false);
        command
            ->add_option(
                "node",
                *file,
                "The node file to make, such as nodes/z.pbtxt or library/f/nodes/z.pbtxt"
            )
            ->type_name("<node>")
            ->required();
        command
            ->add_option("op", *op, "The op of the node, such as AddN, or a function of the graph")
            ->type_name("<op>")
            ->required();
        command
            ->add_option(
                "-i,--input",
                *inputs,
                "An input, in order: x, x:1, or ^x for a control input"
            )
            ->type_name("<input>");
        command
            ->add_option(
                "-a,--attr",
                *attrs,
                "An attribute: T=float, shape='[? 3]', value='[1 2]' or an AttrValue in braces; T "
                "and "
                "the like are inferred"
            )
            ->type_name("<name=value>");
        command->add_option("-d,--device", *device, "The device of the node")
            ->type_name("<device>");
        const CommentOption comment_option;
        comment_option.AddTo(command, *comment, "of the node");
        command->add_flag(
            "-n,--dry-run",
            *dry_run,
            "Check the node and print its text, write nothing"
        );
        command->add_flag(
            "-m,--mkdir",
            *mkdir,
            "Make the scopes of the node that are missing, as mkdir -p"
        );
        command->callback([file, op, inputs, attrs, device, comment, dry_run, mkdir, &logger] {
            const ::empiric::inner::definition::Validator validator;
            const ::empiric::inner::definition::Completer completer;
            const ::empiric::inner::definition::FunctionChecker function_checker;
            const ::empiric::inner::definition::NodeChecker node_checker;
            const inner::graph::Checker checker(completer, function_checker, node_checker);
            const inner::graph::PartExtractor parts;
            const inner::graph::EditChecker edits(checker, parts);
            const PutChecker put_checker(edits, parts, completer, validator);
            const ::empiric::inner::definition::TextFormatter text_formatter;
            const ::empiric::inner::definition::TextParser text_parser;
            const ::empiric::inner::tensor::Parser tensor_parser;
            const ::empiric::inner::op::Registry registry;
            const AreaExtractor areas;
            const OutputFormatter outputs(registry);
            const inner::client::Locator locator;
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::op::LibraryLoader library_loader;
            const inner::client::Reader mount_reader(text_parser, mounts, library_loader);
            const inner::client::Writer mount_writer;
            const inner::client::PathFormatter paths;
            const Reader reader(areas, outputs, locator, mount_reader, paths);
            const inner::attr::OpDefReader op_defs(registry);
            const inner::attr::BodyBuilder bodies(op_defs);
            const inner::attr::Parser parser(tensor_parser, text_parser);
            const inner::attr::Converter converter;
            const inner::attr::Editor attr_editor(parser, converter);
            const Editor editor(bodies);
            const Writer writer(mount_writer, text_formatter, put_checker, logger);
            const Maker maker(
                reader,
                editor,
                writer,
                op_defs,
                attr_editor,
                bodies,
                locator,
                mount_reader,
                logger
            );

            maker.Make(
                *file,
                {.op = *op,
                 .inputs = *inputs,
                 .attrs = *attrs,
                 .device = *device,
                 .comment = *comment,
                 .dry_run = *dry_run,
                 .mkdir = *mkdir}
            );
        });

        return command;
    }

}
