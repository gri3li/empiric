// empiric fn ch <function> [-i name:type]... [--rm-input name]... [-o
// name:type]... [--rm-output name]... [--ret output=input]... [--dry-run]:
// changes the signature and the ret of a function and keeps the rest, its
// body too, checked as empiricd checks it: a refused change prints why and
// writes nothing. Removed first, then added at the end; an output removed
// takes its ret with it. An input of --ret is written as node mk reads it in
// a body: mul is mul:z:0.

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "client/client.h"
#include "cmd/empiric/components/function_editor.h"
#include "cmd/empiric/components/function_reader.h"
#include "cmd/empiric/components/function_writer.h"
#include "definition/edit.h"
#include "empiric_fn.h"

namespace empiric {

// What only empiric fn ch uses.
namespace fn_ch {

// Removes the argument `name` of `args`; CLI::ValidationError of `option` if
// there is none.
template <class Args>
void RemoveArg(Args& args, const std::string& option, const std::string& name) {
    const auto it =
        std::find_if(args.begin(), args.end(), [&](const auto& arg) { return arg.name() == name; });
    if (it == args.end()) {
        throw CLI::ValidationError(option, name + ": the function has none");
    }
    args.erase(it);
}

} // namespace fn_ch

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

        const client::NodeFile located = client::LocateFunction(*name);
        const std::string& function = located.location.function;
        const tensorflow::GraphDef def = client::ReadGraph(located.root);
        tensorflow::FunctionDef changed = reader.Get(def, function, *name);
        tensorflow::OpDef& signature = *changed.mutable_signature();
        for (const std::string& input : *rm_inputs) {
            fn_ch::RemoveArg(*signature.mutable_input_arg(), "--rm-input", input);
        }
        for (const std::string& output : *rm_outputs) {
            fn_ch::RemoveArg(*signature.mutable_output_arg(), "--rm-output", output);
            changed.mutable_ret()->erase(output);
        }
        for (const std::string& input : *inputs) {
            *signature.add_input_arg() = editor.ParseArg("--input", input);
        }
        for (const std::string& output : *outputs) {
            *signature.add_output_arg() = editor.ParseArg("--output", output);
        }
        editor.SetRet(changed, def, *ret);
        changed.clear_node_def();
        editor.Checked(def, function, [&](tensorflow::GraphDef& next) {
            definition::PutFunction(next, changed);
        });
        if (*dry_run) {
            std::fputs(writer.Text(changed).c_str(), stdout);
            return;
        }
        writer.Write(located.root, changed);
    });
    return command;
}

} // namespace empiric
