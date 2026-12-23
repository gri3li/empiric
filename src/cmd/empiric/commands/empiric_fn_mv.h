// empiric fn mv <function> <name>: renames a function, as mv of its
// directory does, and what calls it follows: the op of a node, a function in
// an attribute, a gradient. It tells why first: a name taken by a function
// or by an op of TensorFlow.

#pragma once

#include <CLI/CLI.hpp>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>

#include "client/client.h"
#include "cmd/empiric/components/function_editor.h"
#include "cmd/empiric/components/function_reader.h"
#include "definition/check.h"
#include "definition/edit.h"
#include "empiric_fn.h"
#include "layout/layout.h"

namespace empiric {

inline CLI::App* EmpiricFnMv(CLI::App& group) {
    CLI::App* command = group.add_subcommand("mv", "Rename a function, and what calls it follows");
    auto from = std::make_shared<std::string>();
    auto to = std::make_shared<std::string>();
    command->add_option("function", *from, "The function, such as SquareOf or library/SquareOf")
        ->type_name("<function>")
        ->required();
    command->add_option("name", *to, "Its new name")->type_name("<name>")->required();
    command->callback([from, to] {
        const FunctionEditor editor;
        const FunctionReader reader;

        const client::NodeFile located = client::LocateFunction(*from);
        const std::string& function = located.location.function;
        const tensorflow::GraphDef def = client::ReadGraph(located.root);
        reader.Get(def, function, *from);
        if (definition::IsOp(*to)) {
            throw std::runtime_error(*to + ": an op of TensorFlow, which no function is named as");
        }
        editor.Checked(def, *to, [&](tensorflow::GraphDef& next) {
            definition::RenameFunction(next, function, *to);
        });
        const std::string a = (located.root / layout::FunctionPath(function)).string();
        const std::string b = (located.root / layout::FunctionPath(*to)).string();
        if (std::rename(a.c_str(), b.c_str()) != 0) {
            throw std::runtime_error(
                *from + ": " + std::strerror(errno) +
                "; the graph changed after the check, see the log of empiricd (empiric mount show)"
            );
        }
    });
    return command;
}

} // namespace empiric
