// empiric fn mv: renames a function and what calls it, as mv of its directory
// does, but tells why first.
//
// docs/commands/fn.md#fn-mv

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>

#include "cmd/empiric/handlers/fn/inner/editor.h"
#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/handlers/fn/inner/renamer.h"
#include "cmd/empiric/inner/attr/body_builder.h"
#include "cmd/empiric/inner/attr/op_def_reader.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/definition/function_checker.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/text_parser.h"
#include "inner/definition/validator.h"
#include "inner/mounts/registry.h"
#include "inner/op/library_loader.h"
#include "inner/op/registry.h"

namespace empiric::cmd::empiric::handlers::fn {

    inline CLI::App* Mv(CLI::App& group) {
        CLI::App* command = group.add_subcommand(
            "mv",
            "Rename a function, and what calls it follows"
        );
        const auto from = std::make_shared<std::string>();
        const auto to = std::make_shared<std::string>();
        command->add_option("function", *from, "The function, such as SquareOf or library/SquareOf")
            ->type_name("<function>")
            ->required();
        command->add_option("name", *to, "Its new name")->type_name("<name>")->required();
        command->callback([from, to] {
            const ::empiric::inner::definition::FunctionChecker function_checker;
            const ::empiric::inner::definition::Validator validator;
            const ::empiric::inner::definition::FunctionEditor function_editor(validator);
            const ::empiric::inner::definition::TextParser text_parser;
            const ::empiric::inner::op::Registry registry;
            const inner::attr::OpDefReader op_defs(registry);
            const inner::attr::BodyBuilder bodies(op_defs);
            const Editor editor(bodies, function_checker);
            const inner::client::Locator locator;
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::op::LibraryLoader library_loader;
            const inner::client::Reader mount_reader(text_parser, mounts, library_loader);
            const inner::client::PathFormatter paths;
            const Reader reader(paths);
            const Renamer renamer(reader, editor, locator, mount_reader, function_editor, registry);

            renamer.Rename(*from, *to);
        });

        return command;
    }

}
