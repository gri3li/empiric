// empiric board ls [-o field]: the boards of this machine, a line each: the
// graph of its logdir, which names it to empiric board show, or the fields
// of --field of cmd/empiric/inner/process/status.h, apart by a tab. A board on a logdir of
// no graph, of TensorBoard by hand, has "-" for its graph: --field logdir
// tells it.
//
//   $ empiric board ls --field graph,listen
//   /g/graph.pbtxt	http://127.0.0.1:6006

#pragma once

#include <CLI/CLI.hpp>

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

inline CLI::App* Ls(CLI::App& board, const ::empiric::inner::text::ColorMode& color_mode) {
    CLI::App* command = board.add_subcommand("ls", "List the boards of this machine, a line each");
    const inner::process::StatusFieldOption field_option;
    const inner::process::StatusFieldOption::Selection fields =
        field_option.AddTo(command, inner::process::Status::Kind::kBoard);
    command->callback([fields, &color_mode] {
        const ::empiric::inner::mounts::Registry mounts;
        const ::empiric::inner::mounts::ProcessReader processes;
        const Registry registry;
        const GraphReader graphs(mounts);
        const StatusReader reader(registry, graphs, mounts, processes);
        const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
        const inner::process::StatusPrinter printer(colorizer);

        printer.PrintList(reader.ReadAll(), *fields);
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::board
