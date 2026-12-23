// empiric fn ls: the functions of the graph, a line each, in the form of
// components/function_list_printer.h.

#pragma once

#include <CLI/CLI.hpp>

#include "cmd/empiric/components/function_list_printer.h"
#include "cmd/empiric/components/op_signature_formatter.h"
#include "components/text_colorizer.h"
#include "style/style.h"

namespace empiric {

inline CLI::App* EmpiricFnLs(CLI::App& group) {
    CLI::App* command = group.add_subcommand(
        "ls",
        "List the functions of the graph, one per line: name<TAB>signature<TAB>calls"
    );
    command->callback([] {
        const TextColorizer colorizer(style::On(style::Stream::kOut));
        const OpSignatureFormatter formatter(colorizer);
        const FunctionListPrinter printer(formatter);

        printer.Print();
    });
    return command;
}

} // namespace empiric
