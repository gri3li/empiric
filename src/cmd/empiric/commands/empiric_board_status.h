// empiric board status [-o field] <target|source>: the board on the logdir
// of a graph, in the format of status.h, as empiric mount status: its state,
// pid, listen, graph, mount, logdir and log, a line each. None is an error;
// more, of TensorBoard by hand, are apart by an empty line. All the boards
// are of empiric board ls.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "../status.h"
#include "boards/boards.h"

namespace empiric {

inline CLI::App* EmpiricBoardStatus(CLI::App& board) {
    CLI::App* command = board.add_subcommand(
        "status",
        "The board on the logdir of a graph: its state, pid, listen, graph, mount, logdir and log."
    );
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    command->add_option("graph", *dir, "the target of a mount, or its source: a graph")
        ->type_name("<target|source>")
        ->required();
    const status::Selection fields = status::AddField(command);
    command->callback([dir, fields] {
        const std::string logdir = boards::LogdirOf(*dir);
        std::vector<status::Status> statuses;
        for (const boards::Board& one : boards::List()) {
            if (one.logdir == logdir) {
                statuses.push_back(status::Of(one));
            }
        }
        if (statuses.empty()) {
            throw std::runtime_error(boards::NoBoard(*dir));
        }
        status::Print(statuses, *fields);
    });
    return command;
}

} // namespace empiric
