// The boards of a graph brought down, as empiric board down does: stopped,
// waited for, and told of one at a time, "tensorboard 42 stopped".

#pragma once

#include <chrono>
#include <string>

#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::board {

class Stopper {
public:
    // `colorizer` must outlive the stopper.
    explicit Stopper(const ::empiric::inner::text::Colorizer& colorizer)
        : colorizer_(colorizer) {}

    // Stops the boards on the logdir of the graph `name`, the target of a
    // mount or its source, with SIGTERM, and prints each to stdout once it
    // has ended. Throws std::runtime_error when there is none, or one does
    // not end in time.
    void Stop(const std::string& name) const;

private:
    // How long TensorBoard has to end after SIGTERM.
    static constexpr std::chrono::seconds kWait{10};

    const ::empiric::inner::text::Colorizer& colorizer_;
};

} // namespace empiric::cmd::empiric::handlers::board
