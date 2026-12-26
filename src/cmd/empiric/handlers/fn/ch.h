// empiric fn ch: changes the signature and the ret of a function and keeps its
// body, checked before anything is written.
//
// docs/commands/fn.md#fn-ch

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/fn/inner/changer.h"
#include "cmd/empiric/handlers/fn/inner/editor.h"
#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/handlers/fn/inner/writer.h"
#include "cmd/empiric/inner/attr/body_builder.h"
#include "cmd/empiric/inner/attr/op_def_reader.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/client/writer.h"
#include "cmd/empiric/inner/graph/checker.h"
#include "cmd/empiric/inner/graph/edit_checker.h"
#include "cmd/empiric/inner/graph/part_extractor.h"
#include "inner/definition/completer.h"
#include "inner/definition/function_checker.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/node_checker.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "inner/definition/validator.h"
#include "inner/log/logger.h"
#include "inner/mounts/registry.h"
#include "inner/op/library_loader.h"
#include "inner/op/registry.h"

namespace empiric::cmd::empiric::handlers::fn {

    inline CLI::App* Ch(CLI::App& group, const ::empiric::inner::log::Logger& logger) {
        CLI::App* command = group.add_subcommand(
            "ch",
            "Change the arguments, outputs and ret of a function, checked before it is written"
        );
        const auto name = std::make_shared<std::string>();
        const auto inputs = std::make_shared<std::vector<std::string>>();
        const auto rm_inputs = std::make_shared<std::vector<std::string>>();
        const auto outputs = std::make_shared<std::vector<std::string>>();
        const auto rm_outputs = std::make_shared<std::vector<std::string>>();
        const auto ret = std::make_shared<std::vector<std::string>>();
        const auto dry_run = std::make_shared<bool>(false);
        command->add_option("function", *name, "The function, such as SquareOf or library/SquareOf")
            ->type_name("<function>")
            ->required();
        command->add_option("-i,--input", *inputs, "Add an argument at the end: x:float")
            ->type_name("<name:type>");
        command->add_option("--rm-input", *rm_inputs, "Remove an argument")->type_name("<name>");
        command->add_option("-o,--output", *outputs, "Add an output at the end: y:float")
            ->type_name("<name:type>");
        command->add_option("--rm-output", *rm_outputs, "Remove an output, and its ret")
            ->type_name("<name>");
        command->add_option("--ret", *ret, "Set what an output returns: y=mul, y=x")
            ->type_name("<output=input>");
        command->add_flag(
            "-n,--dry-run",
            *dry_run,
            "Check the change and print the file, write nothing"
        );
        command->callback([=, &logger] {
            const ::empiric::inner::definition::Completer completer;
            const ::empiric::inner::definition::FunctionChecker function_checker;
            const ::empiric::inner::definition::NodeChecker node_checker;
            const inner::graph::Checker checker(completer, function_checker, node_checker);
            const inner::graph::PartExtractor parts;
            const inner::graph::EditChecker edits(checker, parts);
            const ::empiric::inner::definition::Validator validator;
            const ::empiric::inner::definition::FunctionEditor function_editor(validator);
            const ::empiric::inner::definition::TextFormatter text_formatter;
            const ::empiric::inner::definition::TextParser text_parser;
            const inner::client::Locator locator;
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::op::LibraryLoader library_loader;
            const inner::client::Reader mount_reader(text_parser, mounts, library_loader);
            const inner::client::Writer mount_writer;
            const inner::client::PathFormatter paths;
            const Reader reader(paths);
            const Writer writer(mount_writer, text_formatter);
            const ::empiric::inner::op::Registry registry;
            const inner::attr::OpDefReader op_defs(registry);
            const inner::attr::BodyBuilder bodies(op_defs);
            const Editor editor(bodies, edits, logger);
            const Changer changer(reader, writer, editor, locator, mount_reader, function_editor);

            changer.Change(
                *name,
                {.inputs = *inputs,
                 .removed_inputs = *rm_inputs,
                 .outputs = *outputs,
                 .removed_outputs = *rm_outputs,
                 .ret = *ret,
                 .dry_run = *dry_run}
            );
        });

        return command;
    }

}
