// empiric board ls [-o field]: the boards of this machine, a line each: the
// graph of its logdir, which names it to empiric board show, or the fields
// of --field of components/status.h, apart by a tab. A board on a logdir of
// no graph, of TensorBoard by hand, has "-" for its graph: --field logdir
// tells it.
//
//   $ empiric board ls --field graph,listen
//   /g/graph.pbtxt	http://127.0.0.1:6006

#pragma once

#include <CLI/CLI.hpp>

#include "cmd/empiric/board/inner/board_status_reader.h"
#include "cmd/empiric/components/status.h"
#include "cmd/empiric/components/status_field_option.h"
#include "cmd/empiric/components/status_printer.h"
#include "components/text_colorizer.h"
#include "style/style.h"

namespace empiric {

inline CLI::App* EmpiricBoardLs(CLI::App& board) {
    CLI::App* command = board.add_subcommand("ls", "List the boards of this machine, a line each");
    const StatusFieldOption field_option;
    const StatusFieldOption::Selection fields = field_option.AddTo(command, Status::Kind::kBoard);
    command->callback([fields] {
        const BoardStatusReader reader;
        const TextColorizer colorizer(style::On(style::Stream::kOut));
        const StatusPrinter printer(colorizer);

        printer.PrintList(reader.ReadAll(), *fields);
    });
    return command;
}

} // namespace empiric
