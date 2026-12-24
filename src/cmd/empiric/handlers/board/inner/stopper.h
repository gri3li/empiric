// The boards of a graph brought down, as empiric board down does: stopped,
// waited for, and told of one at a time, "tensorboard 42 stopped".

#pragma once

#include <chrono>
#include <string>

#include "cmd/empiric/handlers/board/inner/graph_reader.h"
#include "cmd/empiric/handlers/board/inner/registry.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::board {

    class Stopper {
      public:
        // What it takes must outlive the stopper.
        Stopper(
            const ::empiric::inner::text::Colorizer& colorizer,
            const Registry& registry,
            const GraphReader& graphs
        )
            : colorizer_(colorizer)
            , registry_(registry)
            , graphs_(graphs) {}

        // Stops the boards on the logdir of the graph `name`, the target of a
        // mount or its source, with SIGTERM, and prints each to stdout once it
        // has ended. Throws std::runtime_error when there is none, or one does
        // not end in time.
        void Stop(const std::string& name) const;

      private:
        // How long TensorBoard has to end after SIGTERM.
        static constexpr std::chrono::seconds kWait{10};

        const ::empiric::inner::text::Colorizer& colorizer_;
        const Registry& registry_;
        const GraphReader& graphs_;
    };

}
