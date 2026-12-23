// empiric fn mv <function> <name>: renames a function, as mv of its
// directory does, and what calls it follows: the op of a node, a function in
// an attribute, a gradient. It tells why first: a name taken by a function
// or by an op of TensorFlow.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>

#include "cmd/empiric/handlers/fn/inner/editor.h"
#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/handlers/fn/inner/renamer.h"

namespace empiric::cmd::empiric::handlers::fn {

inline CLI::App* Mv(CLI::App& group) {
    CLI::App* command = group.add_subcommand("mv", "Rename a function, and what calls it follows");
    auto from = std::make_shared<std::string>();
    auto to = std::make_shared<std::string>();
    command->add_option("function", *from, "The function, such as SquareOf or library/SquareOf")
        ->type_name("<function>")
        ->required();
    command->add_option("name", *to, "Its new name")->type_name("<name>")->required();
    command->callback([from, to] {
        const Editor editor;
        const Reader reader;
        const Renamer renamer(reader, editor);

        renamer.Rename(*from, *to);
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::fn
