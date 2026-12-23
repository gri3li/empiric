// empiric board down target|source: stops the boards on the logdir of a
// graph, named as a mount is, and waits for their end. The graph need not
// be mounted, nor be: its logdir is found by its path.

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>

#include "cmd/empiric/board/inner/board_stopper.h"
#include "components/text_colorizer.h"
#include "style/style.h"

namespace empiric {

inline CLI::App* EmpiricBoardDown(CLI::App& board) {
    CLI::App* command = board.add_subcommand(
        "down",
        "Stop the boards on the logdir of a graph and wait for their end"
    );
    // The values live as long as the command: its callback holds them.
    auto what = std::make_shared<std::string>();
    command->add_option("graph", *what, "The target of a mount, or its source: a graph")
        ->type_name("<target|source>")
        ->required();
    command->callback([what] {
        const TextColorizer colorizer(style::On(style::Stream::kOut));
        const BoardStopper stopper(colorizer);

        stopper.Stop(*what);
    });
    return command;
}

} // namespace empiric
