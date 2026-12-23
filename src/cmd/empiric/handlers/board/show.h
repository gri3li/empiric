// empiric board show [-o field] <target|source>: the board on the logdir of
// a graph, in the format of cmd/empiric/inner/process/status.h, as empiric mount show: its
// state, pid, listen, graph, mount, logdir and log, a line each. None is an
// error; more, of TensorBoard by hand, are apart by an empty line. All the
// boards are of empiric board ls.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>

#include "cmd/empiric/handlers/board/inner/graph_reader.h"
#include "cmd/empiric/handlers/board/inner/registry.h"
#include "cmd/empiric/handlers/board/inner/status_reader.h"
#include "cmd/empiric/inner/process/status.h"
#include "cmd/empiric/inner/process/status_field_option.h"
#include "cmd/empiric/inner/process/status_printer.h"
#include "inner/mounts/process_reader.h"
#include "inner/mounts/registry.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::board {

inline CLI::App* Show(CLI::App& board, const ::empiric::inner::text::ColorMode& color_mode) {
    CLI::App* command = board.add_subcommand(
        "show",
        "Print the state, pid, listen and paths of the board of a graph"
    );
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    command->add_option("graph", *dir, "The target of a mount, or its source: a graph")
        ->type_name("<target|source>")
        ->required();
    const inner::process::StatusFieldOption field_option;
    const inner::process::StatusFieldOption::Selection fields =
        field_option.AddTo(command, inner::process::Status::Kind::kBoard);
    command->callback([dir, fields, &color_mode] {
        const ::empiric::inner::mounts::Registry mounts;
        const ::empiric::inner::mounts::ProcessReader processes;
        const Registry registry;
        const GraphReader graphs(mounts);
        const StatusReader reader(registry, graphs, mounts, processes);
        const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
        const inner::process::StatusPrinter printer(colorizer);

        printer.Print(reader.Read(*dir), *fields);
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::board
