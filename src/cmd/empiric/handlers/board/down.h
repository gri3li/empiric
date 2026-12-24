// empiric board down: stops the boards on the logdir of a graph, which need
// not be mounted, as its logdir is found by its path.
//
// docs/commands/board.md#board-down

#pragma once

#include <CLI/CLI.hpp>
#include <memory>
#include <string>

#include "cmd/empiric/handlers/board/inner/graph_reader.h"
#include "cmd/empiric/handlers/board/inner/registry.h"
#include "cmd/empiric/handlers/board/inner/stopper.h"
#include "inner/mounts/registry.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::board {

    inline CLI::App* Down(CLI::App& board, const ::empiric::inner::text::ColorMode& color_mode) {
        CLI::App* command = board.add_subcommand(
            "down",
            "Stop the boards on the logdir of a graph and wait for their end"
        );
        const auto what = std::make_shared<std::string>();
        command->add_option("graph", *what, "The target of a mount, or its source: a graph")
            ->type_name("<target|source>")
            ->required();
        command->callback([what, &color_mode] {
            const ::empiric::inner::mounts::Registry mounts;
            const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
            const Registry registry;
            const GraphReader graphs(mounts);
            const Stopper stopper(colorizer, registry, graphs);

            stopper.Stop(*what);
        });

        return command;
    }

}
