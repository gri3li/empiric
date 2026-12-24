// empiric fn mk <function> [-i name:type]... [-o name:type]... [--ret
// output=input]... [--dry-run]: makes a function of the library: its
// directory, library/<f>, and its file, with the arguments and outputs given.
// Its body is empty: its nodes come by empiric node mk, so an output is
// returned from an argument here, --ret y=x, or added later by empiric fn ch.
// It is checked as empiricd checks it before anything is made; --dry-run
// prints the file instead.
//
// empiric fn mk <function> --from <scope> [--call name] [--dry-run] makes it
// of the nodes of a scope of nodes/ instead, with a node that calls it in
// their place (fn/inner/scope_extractor.h): the new graph is checked whole, then
// written at once, as graph.pbtxt; --dry-run prints the files it makes,
// changes and removes.
//
// empiric fn mk <function> --from-loop <scope> [--cond name] [--call name]
// [--dry-run] makes it of the body of a loop of control flow v1 in a scope,
// as tf.while_loop makes it, with its condition as the function of --cond,
// <function>_cond by default, and a While in its place (fn/inner/loop_extractor.h);
// written as with --from.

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
#include "cmd/empiric/inner/client/writer.h"
#include "inner/definition/function_checker.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "inner/definition/validator.h"
#include "inner/op/registry.h"

namespace empiric::cmd::empiric::handlers::fn {

inline CLI::App* Mk(CLI::App& group) {
    CLI::App* command = group.add_subcommand(
        "mk",
        "Make a function with its arguments and outputs, checked as empiricd checks it"
    );
    auto name = std::make_shared<std::string>();
    auto inputs = std::make_shared<std::vector<std::string>>();
    auto outputs = std::make_shared<std::vector<std::string>>();
    auto ret = std::make_shared<std::vector<std::string>>();
    auto dry_run = std::make_shared<bool>(false);
    auto from = std::make_shared<std::string>();
    auto call = std::make_shared<std::string>();
    auto from_loop = std::make_shared<std::string>();
    auto cond = std::make_shared<std::string>();
    command->add_option("function", *name, "The function to make, such as Twice or library/Twice")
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
            "Make it of the body of a loop of tf.while_loop in a scope, such as nodes/while, with "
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
    command
        ->add_flag("-n,--dry-run", *dry_run, "Check the function and print its file, make nothing");
    command->callback([=] {
        const ::empiric::inner::definition::FunctionChecker function_checker;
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
        const ::empiric::inner::op::Registry registry;
        const inner::attr::OpDefReader op_defs(registry);
        const inner::attr::BodyBuilder bodies(op_defs);
        const Editor editor(bodies, function_checker);
        const ScopeExtractor scopes(bodies);
        const Functionalizer functionalizer;
        const LoopExtractor loops(scopes, validator, function_editor, registry, functionalizer);
        const Maker maker(
            reader,
            writer,
            editor,
            scopes,
            loops,
            locator,
            mount_reader,
            mount_writer,
            text_formatter,
            function_editor,
            function_checker,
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

} // namespace empiric::cmd::empiric::handlers::fn
