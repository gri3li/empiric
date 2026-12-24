// empiric fn ls: the functions of the graph.
//
// docs/commands/fn.md#fn-ls

#pragma once

#include <CLI/CLI.hpp>

#include "cmd/empiric/handlers/fn/inner/list_printer.h"
#include "cmd/empiric/inner/client/locator.h"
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

    inline CLI::App* Ls(CLI::App& group, const ::empiric::inner::text::ColorMode& color_mode) {
        CLI::App* command = group.add_subcommand(
            "ls",
            "List the functions of the graph, one per line: name<TAB>signature<TAB>calls"
        );
        command->callback([&color_mode] {
            const ::empiric::inner::definition::Validator validator;
            const ::empiric::inner::definition::FunctionEditor function_editor(validator);
            const ::empiric::inner::definition::TextParser text_parser;
            const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
            const ::empiric::inner::op::SignatureFormatter formatter(colorizer);
            const inner::client::Locator locator;
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::op::LibraryLoader library_loader;
            const inner::client::Reader mount_reader(text_parser, mounts, library_loader);
            const ListPrinter printer(formatter, locator, mount_reader, function_editor);

            printer.Print();
        });

        return command;
    }

}
