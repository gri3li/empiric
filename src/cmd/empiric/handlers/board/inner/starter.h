// A board of a graph brought up, as empiric board up does: the one that shows
// its logdir already, or a new one.

#pragma once

#include <string>

#include "cmd/empiric/handlers/board/inner/board.h"
#include "cmd/empiric/handlers/board/inner/graph_reader.h"
#include "cmd/empiric/handlers/board/inner/registry.h"
#include "cmd/empiric/handlers/board/inner/tensorboard_launcher.h"
#include "inner/endpoint/endpoint.h"
#include "inner/log/logger.h"
#include "inner/mounts/registry.h"

namespace empiric::cmd::empiric::handlers::board {

    class Starter {
      public:
        // What it takes must outlive it.
        Starter(
            const TensorBoardLauncher& launcher,
            const Registry& registry,
            const GraphReader& graphs,
            const ::empiric::inner::log::Logger& logger,
            const ::empiric::inner::mounts::Registry& mounts
        )
            : launcher_(launcher)
            , registry_(registry)
            , graphs_(graphs)
            , logger_(logger)
            , mounts_(mounts) {}

        // The board of the graph `name`, the target of a mount or its source, on
        // the logdir <graph>.events. One on that logdir already is not started
        // again: it is returned, with a note on stderr, whatever `at` and
        // `settings` say. Else it is launched at `at`; the graph, the logdir and,
        // when empty, the title of `settings` are filled from `name`. Throws
        // std::runtime_error when there is no such graph, or as Launch().
        Board Start(
            const std::string& name,
            const ::empiric::inner::endpoint::Endpoint& at,
            TensorBoardLauncher::Settings settings
        ) const;

      private:
        const TensorBoardLauncher& launcher_;
        const Registry& registry_;
        const GraphReader& graphs_;
        const ::empiric::inner::log::Logger& logger_;
        const ::empiric::inner::mounts::Registry& mounts_;
    };

}
