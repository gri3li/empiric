// The graph for TensorBoard, in the logdir, at the load and after each save.
// It is not the truth, the graph file is: an error of it is only a warning.
#pragma once

#include <filesystem>

#include "events/events.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiricd::inner::daemon {

class GraphPublisher {
public:
    explicit GraphPublisher(const std::filesystem::path& logdir)
        : writer_(logdir / events::kGraphRun) {}

    void Publish(const tensorflow::GraphDef& def);

private:
    events::GraphWriter writer_;
};

} // namespace empiric::cmd::empiricd::inner::daemon
