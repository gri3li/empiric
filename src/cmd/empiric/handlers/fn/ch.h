// empiric fn ch <function> [-i name:type]... [--rm-input name]... [-o
// name:type]... [--rm-output name]... [--ret output=input]... [--dry-run]:
// changes the signature and the ret of a function and keeps the rest, its
// body too, checked as empiricd checks it: a refused change prints why and
// writes nothing. Removed first, then added at the end; an output removed
// takes its ret with it. An input of --ret is written as node mk reads it in
// a body: mul is mul:z:0.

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
#include "inner/definition/function_checker.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "inner/definition/validator.h"
#include "inner/op/registry.h"

namespace empiric::cmd::empiric::handlers::fn {

inline CLI::App* Ch(CLI::App& group) {
    CLI::App* command = group.add_subcommand(
        "ch",
        "Change the arguments, outputs and ret of a function, checked as empiricd checks it"
    );
    auto name = std::make_shared<std::string>();
    auto inputs = std::make_shared<std::vector<std::string>>();
    auto rm_inputs = std::make_shared<std::vector<std::string>>();
    auto outputs = std::make_shared<std::vector<std::string>>();
    auto rm_outputs = std::make_shared<std::vector<std::string>>();
    auto ret = std::make_shared<std::vector<std::string>>();
    auto dry_run = std::make_shared<bool>(false);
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
    command
        ->add_flag("-n,--dry-run", *dry_run, "Check the change and print the file, write nothing");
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

} // namespace empiric::cmd::empiric::handlers::fn
