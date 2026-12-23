// empiric board ls [-o field]: the boards of this machine, a line each: the
// graph of its logdir, which names it to empiric board show, or the fields
// of --field of components/process_status.h, apart by a tab. A board on a logdir of
// no graph, of TensorBoard by hand, has "-" for its graph: --field logdir
// tells it.
//
//   $ empiric board ls --field graph,listen
//   /g/graph.pbtxt	http://127.0.0.1:6006

#pragma once

#include <CLI/CLI.hpp>

#include "cmd/empiric/board/inner/status_reader.h"
#include "components/process_status.h"
#include "components/process_status_field_option.h"
#include "components/process_status_printer.h"
#include "components/text_colorizer.h"
#include "style/style.h"

namespace empiric::cmd::empiric::board {

inline CLI::App* Ls(CLI::App& board) {
    CLI::App* command = board.add_subcommand("ls", "List the boards of this machine, a line each");
    const ProcessStatusFieldOption field_option;
    const ProcessStatusFieldOption::Selection fields =
        field_option.AddTo(command, ProcessStatus::Kind::kBoard);
    command->callback([fields] {
        const StatusReader reader;
        const TextColorizer colorizer(style::On(style::Stream::kOut));
        const ProcessStatusPrinter printer(colorizer);

        printer.PrintList(reader.ReadAll(), *fields);
    });
    return command;
}

} // namespace empiric::cmd::empiric::board
