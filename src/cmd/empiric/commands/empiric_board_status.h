// empiric board status [dir]: the boards of this machine, a line each, as
// `address<TAB>logdir<TAB>pid`, for cut and grep:
//
//   http://localhost:6006	/graph/logs	1234
//
// With a dir, the root of a mount or a logdir, only those on its logdir; none
// is an error.

#pragma once

#include <CLI/CLI.hpp>
#include <cstdio>
#include <memory>
#include <stdexcept>
#include <string>

#include "empiric_board.h"

namespace empiric {

inline void EmpiricBoardStatus(CLI::App& board) {
    CLI::App* command = board.add_subcommand(
        "status",
        "The boards of this machine, or those on the logdir of a mount: address<TAB>logdir<TAB>pid."
    );
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    command->add_option("dir", *dir, "the root of a mount, or a logdir")->type_name("<dir>");
    command->callback([dir] {
        const std::string logdir = dir->empty() ? "" : board::LogdirOf(*dir);
        bool any = false;
        for (const board::Board& one : board::List()) {
            if (!logdir.empty() && one.logdir != logdir) {
                continue;
            }
            any = true;
            std::printf(
                "%s\t%s\t%d\n",
                board::Url(one).c_str(),
                one.logdir.empty() ? "-" : one.logdir.c_str(),
                static_cast<int>(one.pid)
            );
        }
        if (!any && !logdir.empty()) {
            throw std::runtime_error(logdir + ": no board shows it");
        }
    });
}

} // namespace empiric
