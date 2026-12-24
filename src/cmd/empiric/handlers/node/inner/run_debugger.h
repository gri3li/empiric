// --debug of a run: a summary of each tensor it computes, written by the server
// for Debugger V2 of TensorBoard, in the logdir of the mount. The plugin reads
// the dumps of the logdir as one run, so all write one id of it.

#pragma once

#include <filesystem>
#include <string>

#include "cmd/empiric/handlers/node/inner/run_graph_writer.h"
#include "cmd/empiric/handlers/node/inner/run_inputs.h"
#include "cmd/empiric/handlers/node/inner/run_instrumenter.h"
#include "cmd/empiric/handlers/node/inner/run_outputs.h"
#include "cmd/empiric/handlers/node/inner/run_session.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/log/logger.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class RunDebugger {
      public:
        // The mode of --debug when it has no value, of probe::Mode::kModes, which
        // are the modes of --debug. FULL_TENSOR is not one: the plugin of
        // TensorBoard would deadlock on its traces.
        static constexpr const char* kDefaultMode = "full-health";

        // What it takes must outlive it.
        RunDebugger(
            const inner::client::Reader& mount_reader,
            const RunInstrumenter& instrumenter,
            const RunGraphWriter& graph_writer,
            const ::empiric::inner::log::Logger& logger
        )
            : mount_reader_(mount_reader)
            , instrumenter_(instrumenter)
            , graph_writer_(graph_writer)
            , logger_(logger) {}

        // Adds them to the graph of `session`, `def`, of the mount at `root`, for
        // the tensors of the nodes the run needs, and their targets to `outputs`.
        // `mode` is of probe::Mode::kModes.
        void Add(
            const RunSession& session,
            const tensorflow::GraphDef& def,
            const std::filesystem::path& root,
            const RunInputs& inputs,
            const std::string& mode,
            RunOutputs& outputs
        ) const;

      private:
        // FNV-1a: the same in each build, as std::hash is not.
        static std::string Hash(const std::string& text);

        // The id of the run of Debugger V2 of a logdir: the same for each run and
        // each empiricd of the graph.
        static std::string RunId(const std::string& logdir);

        // A new id of the graph of a run, its "context", so that each run is a
        // graph of its own in the plugin.
        static std::string ContextId();

        const inner::client::Reader& mount_reader_;
        const RunInstrumenter& instrumenter_;
        const RunGraphWriter& graph_writer_;
        const ::empiric::inner::log::Logger& logger_;
    };

}
