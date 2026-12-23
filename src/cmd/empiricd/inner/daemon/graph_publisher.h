// The graph for TensorBoard, in the logdir, at the load and after each save.
// It is not the truth, the graph file is: an error of it is only a warning.
#pragma once

#include <filesystem>

#include "events/events.h"
#include "inner/log/logger.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiricd::inner::daemon {

class GraphPublisher {
public:
    GraphPublisher(const std::filesystem::path& logdir, const ::empiric::inner::log::Logger& logger)
        : writer_(logdir / events::kGraphRun)
        , logger_(logger) {}

    void Publish(const tensorflow::GraphDef& def);

private:
    events::GraphWriter writer_;
    const ::empiric::inner::log::Logger& logger_;
};

} // namespace empiric::cmd::empiricd::inner::daemon
