// empiric fn mk: a new function, empty, from a scope or from a loop, checked
// before anything is written.
//
// docs/commands/fn.md#fn-mk

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/fn/inner/editor.h"
#include "cmd/empiric/handlers/fn/inner/functionalizer.h"
#include "cmd/empiric/handlers/fn/inner/loop_extractor.h"
#include "cmd/empiric/handlers/fn/inner/maker.h"
#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/handlers/fn/inner/scope_extractor.h"
#include "cmd/empiric/handlers/fn/inner/writer.h"
#include "cmd/empiric/inner/attr/body_builder.h"
#include "cmd/empiric/inner/attr/op_def_reader.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/client/source_editor.h"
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
#include "inner/source/loader.h"
#include "inner/source/saver.h"

namespace empiric::cmd::empiric::handlers::fn {

    inline CLI::App* Mk(CLI::App& group, const ::empiric::inner::log::Logger& logger) {
        CLI::App* command = group.add_subcommand(
            "mk",
            "Make a function with its arguments and outputs, checked before it is written"
        );
        const auto name = std::make_shared<std::string>();
        const auto inputs = std::make_shared<std::vector<std::string>>();
        const auto outputs = std::make_shared<std::vector<std::string>>();
        const auto ret = std::make_shared<std::vector<std::string>>();
        const auto dry_run = std::make_shared<bool>(false);
        const auto from = std::make_shared<std::string>();
        const auto call = std::make_shared<std::string>();
        const auto from_loop = std::make_shared<std::string>();
        const auto cond = std::make_shared<std::string>();
        command
            ->add_option("function", *name, "The function to make, such as Twice or library/Twice")
            ->type_name("<function>")
            ->required();
        command->add_option("-i,--input", *inputs, "An argument, in order: x:float")
            ->type_name("<name:type>");
        command->add_option("-o,--output", *outputs, "An output, in order: y:float")
            ->type_name("<name:type>");
        command->add_option("--ret", *ret, "What an output returns: y=x, an argument here")
            ->type_name("<output=input>");
        command
            ->add_option(
                "--from",
                *from,
                "Make it of the nodes of a scope, such as nodes/dense, with a call in their place"
            )
            ->type_name("<scope>");
        command
            ->add_option(
                "--from-loop",
                *from_loop,
                "Make it of the body of a loop of tf.while_loop in a scope, such as nodes/while, "
                "with "
                "a While in its place"
            )
            ->type_name("<scope>");
        command
            ->add_option(
                "--cond",
                *cond,
                "The function of the condition with --from-loop; <function>_cond by default"
            )
            ->type_name("<function>");
        command
            ->add_option(
                "--call",
                *call,
                "The name of the call with --from or --from-loop; the scope by default"
            )
            ->type_name("<name>");
        command->add_flag(
            "-n,--dry-run",
            *dry_run,
            "Check the function and print its file, make nothing"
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
            const inner::client::Locator locator;
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::op::LibraryLoader library_loader;
            const inner::client::Reader mount_reader(mounts, library_loader);
            const inner::client::Writer mount_writer;
            const inner::client::PathFormatter paths;
            const Reader reader(paths);
            const Writer writer(mount_writer, text_formatter);
            const ::empiric::inner::op::Registry registry;
            const inner::attr::OpDefReader op_defs(registry);
            const inner::attr::BodyBuilder bodies(op_defs);
            const Editor editor(bodies, edits, logger);
            const ScopeExtractor scopes(bodies, parts, completer);
            const Functionalizer functionalizer;
            const LoopExtractor loops(
                scopes,
                validator,
                function_editor,
                registry,
                functionalizer,
                parts,
                completer
            );
            const ::empiric::inner::definition::TextParser text_parser;
            const ::empiric::inner::source::Loader source_loader(text_parser);
            const ::empiric::inner::source::Saver source_saver(text_formatter);
            const inner::client::SourceEditor sources(mounts, source_loader, source_saver);
            const Maker maker(
                reader,
                writer,
                editor,
                scopes,
                loops,
                locator,
                mount_reader,
                sources,
                function_editor,
                edits,
                registry
            );

            maker.Make(
                *name,
                {.inputs = *inputs,
                 .outputs = *outputs,
                 .ret = *ret,
                 .from = *from,
                 .from_loop = *from_loop,
                 .cond = *cond,
                 .call = *call,
                 .dry_run = *dry_run}
            );
        });

        return command;
    }

}
