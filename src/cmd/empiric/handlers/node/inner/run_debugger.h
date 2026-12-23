// The ops of --debug added to the graph of a run, its own copy: a summary of
// each tensor for Debugger V2 of TensorBoard, in the logdir of the mount.

#pragma once

#include <filesystem>
#include <string>

#include "cmd/empiric/handlers/node/inner/run_inputs.h"
#include "cmd/empiric/handlers/node/inner/run_outputs.h"
#include "cmd/empiric/handlers/node/inner/run_session.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/log/logger.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::node {

class RunDebugger {
public:
    // What it takes must outlive it.
    RunDebugger(
        const inner::client::Reader& mount_reader,
        const ::empiric::inner::log::Logger& logger
    )
        : mount_reader_(mount_reader)
        , logger_(logger) {}

    // Adds them to the graph of `session`, `def`, of the mount at `root`, for
    // the tensors of the nodes the run needs, and their targets to `outputs`.
    // `mode` is of probe::Mode::kModes.
    void
    Add(const RunSession& session,
        const tensorflow::GraphDef& def,
        const std::filesystem::path& root,
        const RunInputs& inputs,
        const std::string& mode,
        RunOutputs& outputs) const;

private:
    const inner::client::Reader& mount_reader_;
    const ::empiric::inner::log::Logger& logger_;
};

} // namespace empiric::cmd::empiric::handlers::node
