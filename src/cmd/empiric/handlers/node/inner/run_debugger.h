// The ops of --debug added to the graph of a run, its own copy: a summary of
// each tensor for Debugger V2 of TensorBoard, in the logdir of the mount.

#pragma once

#include <filesystem>
#include <string>

#include "cmd/empiric/handlers/node/inner/run_inputs.h"
#include "cmd/empiric/handlers/node/inner/run_outputs.h"
#include "cmd/empiric/handlers/node/inner/run_session.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::node {

class RunDebugger {
public:
    // Adds them to the graph of `session`, `def`, of the mount at `root`, for
    // the tensors of the nodes the run needs, and their targets to `outputs`.
    // `mode` is of probe::kModes.
    void
    Add(const RunSession& session,
        const tensorflow::GraphDef& def,
        const std::filesystem::path& root,
        const RunInputs& inputs,
        const std::string& mode,
        RunOutputs& outputs) const;
};

} // namespace empiric::cmd::empiric::handlers::node
