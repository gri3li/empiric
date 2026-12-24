// empiric fn show: one function of the graph, as op show tells an op.
//
// docs/commands/fn.md#fn-show

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>

#include "cmd/empiric/handlers/fn/inner/details_printer.h"
#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/text_parser.h"
#include "inner/definition/validator.h"
#include "inner/mounts/registry.h"
#include "inner/op/library_loader.h"
#include "inner/op/signature_formatter.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::fn {

    inline CLI::App* Show(CLI::App& group, const ::empiric::inner::text::ColorMode& color_mode) {
        CLI::App* command = group.add_subcommand(
            "show",
            "Print a function: its signature, description, arguments, ret, what calls it and the "
            "files of its body"
        );
        const auto name = std::make_shared<std::string>();
        command->add_option("function", *name, "The function, such as SquareOf or library/SquareOf")
            ->type_name("<function>")
            ->required();
        command->callback([name, &color_mode] {
            const ::empiric::inner::definition::Validator validator;
            const ::empiric::inner::definition::FunctionEditor function_editor(validator);
            const ::empiric::inner::definition::TextParser text_parser;
            const inner::client::Locator locator;
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::op::LibraryLoader library_loader;
            const inner::client::Reader mount_reader(text_parser, mounts, library_loader);
            const inner::client::PathFormatter paths;
            const Reader reader(paths);

            const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
            const ::empiric::inner::op::SignatureFormatter formatter(colorizer);

            const DetailsPrinter printer(
                reader,
                formatter,
                colorizer,
                locator,
                mount_reader,
                paths,
                function_editor
            );

            printer.Print(*name);
        });

        return command;
    }

}
