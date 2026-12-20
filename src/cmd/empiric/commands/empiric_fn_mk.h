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
// their place (empiric_fn_from.h): the new graph is checked whole, then
// written at once, as graph.pbtxt; --dry-run prints the files it makes,
// changes and removes.

#pragma once

#include <CLI/CLI.hpp>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "attr/attr.h"
#include "client/client.h"
#include "definition/check.h"
#include "definition/edit.h"
#include "empiric_fn.h"
#include "empiric_fn_from.h"
#include "layout/layout.h"

namespace empiric {

// What empiric fn mk and ch share.
namespace fn_mk {

// Sets the ret of `function` from `pairs`, output=input, each of an output
// it has; an input is written as node mk reads it in a body, mul as mul:z:0.
inline void SetRet(
    tensorflow::FunctionDef& function,
    const tensorflow::GraphDef& graph,
    const std::vector<std::string>& pairs
) {
    for (const std::string& pair : pairs) {
        const size_t eq = pair.find('=');
        if (eq == std::string::npos) {
            throw CLI::ValidationError("--ret", pair + ": not output=input, such as y=mul");
        }
        const std::string output = pair.substr(0, eq);
        bool found = false;
        for (const auto& arg : function.signature().output_arg()) {
            found = found || arg.name() == output;
        }
        if (!found) {
            throw CLI::ValidationError("--ret", pair + ": no output " + output);
        }
        (*function.mutable_ret())[output] =
            attr::BodyInput(graph, function.signature().name(), pair.substr(eq + 1));
    }
}

} // namespace fn_mk

inline CLI::App* EmpiricFnMk(CLI::App& group) {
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
    command->add_option("--call", *call, "The name of the call with --from; the scope by default")
        ->type_name("<name>");
    command
        ->add_flag("-n,--dry-run", *dry_run, "Check the function and print its file, make nothing");
    command->callback([=] {
        namespace fs = std::filesystem;
        const client::NodeFile located = client::LocateFunction(*name);
        const std::string& function = located.location.function;
        const tensorflow::GraphDef def = client::ReadGraph(located.root);
        if (fn::Find(def, function)) {
            throw std::runtime_error(*name + ": the function exists; empiric fn ch changes it");
        }
        if (definition::IsOp(function)) {
            throw std::runtime_error(*name + ": " + function + " is an op of TensorFlow");
        }
        if (!from->empty()) {
            if (!inputs->empty() || !outputs->empty() || !ret->empty()) {
                throw CLI::ValidationError(
                    "--from",
                    "the arguments, outputs and ret come of the scope: no -i, -o or --ret"
                );
            }
            const client::NodeFile scope = client::LocateNodes(*from);
            if (scope.location.kind != layout::Kind::kScope || scope.location.name.empty() ||
                !scope.location.function.empty() || scope.root != located.root) {
                throw std::runtime_error(*from + ": not a scope of nodes/ of this mount");
            }
            const std::string caller = call->empty() ? scope.location.name : *call;
            const fn_from::Extracted extracted =
                fn_from::Extract(def, scope.location.name, function, caller);
            const definition::Checked checked(extracted.def);
            definition::CheckFunction(extracted.def, function);
            if (*dry_run) {
                for (const std::string& change : extracted.changes) {
                    std::printf("%s\n", change.c_str());
                }
                return;
            }
            try {
                client::WriteNode(
                    located.root / "graph.pbtxt",
                    definition::GraphText(extracted.def),
                    false
                );
            } catch (const std::runtime_error& error) {
                throw std::runtime_error(
                    std::string(error.what()) +
                    "; the graph changed after the check, see the log of empiricd (empiric mount "
                    "show)"
                );
            }
            return;
        }
        tensorflow::FunctionDef made;
        made.mutable_signature()->set_name(function);
        for (const std::string& input : *inputs) {
            *made.mutable_signature()->add_input_arg() = fn::ParseArg("--input", input);
        }
        for (const std::string& output : *outputs) {
            *made.mutable_signature()->add_output_arg() = fn::ParseArg("--output", output);
        }
        fn_mk::SetRet(made, def, *ret);
        // The body is empty: an output returns an argument, or nothing yet.
        for (const auto& arg : made.signature().output_arg()) {
            if (!made.ret().contains(arg.name())) {
                throw CLI::ValidationError(
                    "--ret",
                    arg.name() + ": an output returns nothing; the body is empty, so --ret " +
                        arg.name() + "=<argument>, or empiric fn ch -o once the body has nodes"
                );
            }
        }
        fn::Checked(def, function, [&](tensorflow::GraphDef& next) {
            definition::MakeFunction(next, function);
            definition::PutFunction(next, made);
        });
        if (*dry_run) {
            std::fputs(fn::FileText(made).c_str(), stdout);
            return;
        }
        const fs::path dir = located.root / layout::FunctionPath(function);
        if (!fs::create_directory(dir)) {
            throw std::runtime_error(*name + ": the function exists; empiric fn ch changes it");
        }
        try {
            fn::Write(located.root, made);
        } catch (...) {
            std::error_code ignored;
            fs::remove(dir, ignored);
            throw;
        }
    });
    return command;
}

} // namespace empiric
