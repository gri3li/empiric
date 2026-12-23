// empiric fn: the functions of the library of a graph, as wholes: list, show,
// make, change, rename, remove. The nodes of a body are of empiric node, by
// their files, library/<f>/nodes/. A function is named by its name in the
// mount of the current directory, or by its path, library/<f>. Without a
// command, it prints its help.

#pragma once

#include <CLI/CLI.hpp>
#include <iostream>
#include <string>

#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/types.h"

namespace empiric {

// What the commands of empiric fn share.
namespace fn {

// The type of an argument without its painting: T, float, N * T, ref T.
inline std::string ArgType(const tensorflow::OpDef::ArgDef& arg) {
    std::string type;
    if (!arg.type_list_attr().empty()) {
        type = arg.type_list_attr();
    } else if (!arg.type_attr().empty()) {
        type = arg.type_attr();
    } else {
        type = tensorflow::DataTypeString(arg.type());
    }
    if (!arg.number_attr().empty()) {
        type = arg.number_attr() + " * " + type;
    }
    return arg.is_ref() ? "ref " + type : type;
}

// The signature without the name: (x: float, k: int32) -> y: float.
inline std::string Signature(const tensorflow::OpDef& signature) {
    const auto args = [](const auto& list) {
        std::string text;
        for (const auto& arg : list) {
            text += (text.empty() ? "" : ", ") + arg.name() + ": " + ArgType(arg);
        }
        return text;
    };
    return "(" + args(signature.input_arg()) + ") -> " + args(signature.output_arg());
}

} // namespace fn

// The group: main() adds its commands to what it returns.
inline CLI::App& EmpiricFn(CLI::App& empiric) {
    CLI::App* group = empiric.add_subcommand(
        "fn",
        "Manage the functions of the library of a graph, library/ of a mount"
    );
    group->callback([group] {
        if (group->get_subcommands().empty()) {
            std::cout << group->help();
        }
    });
    return *group;
}

} // namespace empiric
