// empiric fn show <function>: one function of the graph, as op show tells an
// op, in the form of fn/inner/details_printer.h.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>

#include "cmd/empiric/handlers/fn/inner/details_printer.h"
#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "inner/op/signature_formatter.h"
#include "inner/text/colorizer.h"
#include "style/style.h"

namespace empiric::cmd::empiric::handlers::fn {

inline CLI::App* Show(CLI::App& group) {
    CLI::App* command = group.add_subcommand(
        "show",
        "Print a function: its signature, description, arguments, ret, what calls it and the "
        "files of its body"
    );
    auto name = std::make_shared<std::string>();
    command->add_option("function", *name, "The function, such as SquareOf or library/SquareOf")
        ->type_name("<function>")
        ->required();
    command->callback([name] {
        const Reader reader;

        const ::empiric::inner::text::Colorizer colorizer(style::On(style::Stream::kOut));
        const ::empiric::inner::op::SignatureFormatter formatter(colorizer);

        const DetailsPrinter printer(reader, formatter, colorizer);

        printer.Print(*name);
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::fn
