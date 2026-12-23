// empiric fn: the functions of the library of a graph, as wholes: list, show,
// make, change, rename, remove. The nodes of a body are of empiric node, by
// their files, library/<f>/nodes/. A function is named by its name in the
// mount of the current directory, or by its path, library/<f>. Without a
// command, it prints its help.

#pragma once

#include <CLI/CLI.hpp>
#include <filesystem>
#include <iostream>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "client/client.h"
#include "definition/check.h"
#include "definition/edit.h"
#include "definition/text.h"
#include "layout/layout.h"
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

// An argument of the command line, name:type, as x:float or x:DT_FLOAT.
// Throws CLI::ValidationError of `option`.
inline tensorflow::OpDef::ArgDef ParseArg(const std::string& option, const std::string& text) {
    const size_t colon = text.find(':');
    if (colon == std::string::npos || colon == 0) {
        throw CLI::ValidationError(option, text + ": not name:type, such as x:float");
    }
    std::string type_text = text.substr(colon + 1);
    tensorflow::DataType type = tensorflow::DT_INVALID;
    std::string upper = "DT_";
    for (const char c : type_text) {
        upper += static_cast<char>(std::toupper(static_cast<unsigned char>(c)));
    }
    if (!tensorflow::DataType_Parse(type_text, &type) &&
        !tensorflow::DataType_Parse(upper, &type)) {
        throw CLI::ValidationError(option, text + ": no type " + type_text + ", such as float");
    }
    tensorflow::OpDef::ArgDef arg;
    arg.set_name(text.substr(0, colon));
    arg.set_type(type);
    return arg;
}

// `def` with `edit`, checked as empiricd checks a change of the function
// `name`: the structure, the whole graph, then the function by a call of its
// own. Throws std::runtime_error, or tf::Error, with why.
template <class Edit>
tensorflow::GraphDef Checked(const tensorflow::GraphDef& def, const std::string& name, Edit edit) {
    tensorflow::GraphDef next = def;
    try {
        edit(next);
    } catch (const definition::EditError& error) {
        throw std::runtime_error(error.what());
    }
    const definition::Checked checked(next);
    definition::CheckFunction(next, name);
    return next;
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
