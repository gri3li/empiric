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

#include "cmd/empiric/components/function_changer.h"
#include "cmd/empiric/components/function_editor.h"
#include "cmd/empiric/components/function_reader.h"
#include "cmd/empiric/components/function_writer.h"
#include "empiric_fn.h"

namespace empiric {

inline CLI::App* EmpiricFnCh(CLI::App& group) {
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
        const FunctionReader reader;
        const FunctionWriter writer;
        const FunctionEditor editor;
        const FunctionChanger changer(reader, writer, editor);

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

} // namespace empiric
