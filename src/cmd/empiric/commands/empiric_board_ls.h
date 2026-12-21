// empiric board ls [-o field]: the boards of this machine, a line each:
// the graph of its logdir, which names it to empiric board show, or the
// fields of --field of status.h, apart by a tab. A board on a logdir of no graph,
// of TensorBoard by hand, has "-" for its graph: --field logdir tells it.
//
//   $ empiric board ls --field graph,listen
//   /g/graph.pbtxt	http://127.0.0.1:6006

#pragma once

#include <CLI/CLI.hpp>
#include <vector>

#include "../status.h"
#include "boards/boards.h"

namespace empiric {

inline CLI::App* EmpiricBoardLs(CLI::App& board) {
    CLI::App* command = board.add_subcommand("ls", "List the boards of this machine, a line each");
    const status::Selection fields = status::AddField(command, status::Kind::kBoard);
    command->callback([fields] {
        std::vector<status::Status> all;
        for (const boards::Board& one : boards::List()) {
            all.push_back(status::Of(one));
        }
        status::List(all, *fields);
    });
    return command;
}

} // namespace empiric
