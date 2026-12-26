// empiric node ch: changes some fields of a node file and leaves the rest,
// checked before anything is written.
//
// docs/commands/node.md#node-ch

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/area_extractor.h"
#include "cmd/empiric/handlers/node/inner/changer.h"
#include "cmd/empiric/handlers/node/inner/comment_option.h"
#include "cmd/empiric/handlers/node/inner/editor.h"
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

    inline CLI::App* Ch(CLI::App& node, const ::empiric::inner::log::Logger& logger) {
        CLI::App* command = node.add_subcommand(
            "ch",
            "Change fields of a node file and keep the rest, checked before it is written"
        );
        const auto file = std::make_shared<std::string>();
        const auto replaced = std::make_shared<std::vector<std::string>>();
        const auto added = std::make_shared<std::vector<std::string>>();
        const auto removed = std::make_shared<std::vector<std::string>>();
        const auto attrs = std::make_shared<std::vector<std::string>>();
        const auto dropped = std::make_shared<std::vector<std::string>>();
        const auto device = std::make_shared<std::string>();
        const auto comment = std::make_shared<std::vector<std::string>>();
        const auto uncomment = std::make_shared<bool>(false);
        const auto dry_run = std::make_shared<bool>(false);
        command->add_option("node", *file, "The node file to change, such as nodes/y.pbtxt")
            ->type_name("<node>")
            ->required();
        command->add_option("-i,--input", *replaced, "Replace the input n, 0 the first: 1=z")
            ->type_name("<n=input>");
        command->add_option("--add-input", *added, "Add an input at the end: x, x:1 or ^x")
            ->type_name("<input>");
        command->add_option("--rm-input", *removed, "Remove the input n, 0 the first")
            ->type_name("<n>");
        command
            ->add_option(
                "-a,--attr",
                *attrs,
                "Set an attribute, as node mk reads it; a change of the inputs infers T and the "
                "like "
                "anew"
            )
            ->type_name("<name=value>");
        command->add_option("--rm-attr", *dropped, "Remove an attribute, back to its default")
            ->type_name("<name>");
        CLI::Option* device_option =
            command->add_option("-d,--device", *device, "The device of the node, '' for none")
                ->type_name("<device>");
        const CommentOption comment_option;
        comment_option.AddTo(command, *comment, "in place of the one of the node");
        command->add_flag("--rm-comment", *uncomment, "Remove the comment of the node");
        command->add_flag(
            "-n,--dry-run",
            *dry_run,
            "Check the change and print the node, write nothing"
        );
        command->callback([=, &logger] {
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
            // Here, not by excludes(), which --help would print.
            if (!comment->empty() && *uncomment) {
                throw CLI::ValidationError("--comment and --rm-comment: one or the other");
            }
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
            const Changer changer(
                reader,
                editor,
                writer,
                op_defs,
                attr_editor,
                bodies,
                locator,
                mount_reader,
                text_parser
            );

            changer.Change(
                *file,
                {.replaced = *replaced,
                 .added = *added,
                 .removed = *removed,
                 .attrs = *attrs,
                 .dropped = *dropped,
                 .device = device_option->count() > 0 ? std::optional(*device) : std::nullopt,
                 .comment = *comment,
                 .uncomment = *uncomment,
                 .dry_run = *dry_run}
            );
        });

        return command;
    }

}
