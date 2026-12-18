// empiric board status [-o field] [target|source]: the boards of this
// machine, or those on the logdir of a graph, in the format of
// status.h, as empiric mount status: a block each, named by its
// address, with its state, pid, listen, graph, logdir and log. With a mount
// or a graph, none is an error.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "../status.h"
#include "boards/boards.h"

namespace empiric {

inline void EmpiricBoardStatus(CLI::App& board) {
    CLI::App* command = board.add_subcommand(
        "status",
        "The boards of this machine, or those on the logdir of a graph: its state, pid, listen, "
        "graph, logdir and log."
    );
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    command
        ->add_option(
            "graph",
            *dir,
            "the target of a mount, or its source: a graph; all of them without it"
        )
        ->type_name("<target|source>");
    const status::Selection fields = status::AddField(command);
    command->callback([dir, fields] {
        const std::string logdir = dir->empty() ? "" : boards::LogdirOf(*dir);
        std::vector<status::Status> statuses;
        for (const boards::Board& one : boards::List()) {
            if (logdir.empty() || one.logdir == logdir) {
                statuses.push_back(status::Of(one));
            }
        }
        if (statuses.empty() && !logdir.empty()) {
            throw std::runtime_error(boards::NoBoard(*dir));
        }
        status::Print(statuses, *fields);
    });
}

} // namespace empiric
