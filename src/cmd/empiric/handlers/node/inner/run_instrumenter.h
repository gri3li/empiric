// The debug ops of --debug added to the graph of a run, its own copy, after the
// import of graph.pbtxt, which does not change. For each output a probe
// (inner/probe/), DebugNumericSummaryV2, then a DebugIdentityV2 that writes it;
// no-tensor has the identity only. The identities are targets of the run, so
// it computes nothing more. circular_buffer_size is -1: every trace is written.
//
// An output that probe::Builder::Takes() refuses is left out: a debug op that
// reads a variable before its Assign would fail the run, and a target in a
// frame of a loop cannot run.

#pragma once

#include <set>
#include <string>
#include <vector>

#include "inner/probe/builder.h"
#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class RunInstrumenter {
      public:
        // The debug ops of a run, added to its graph.
        struct Instrumented {
            std::vector<TF_Operation*> targets; // to run with the run
            std::vector<std::string> ops; // the nodes of the tensors written
            int tensors = 0;
        };

        // `probes` must outlive the instrumenter.
        explicit RunInstrumenter(const ::empiric::inner::probe::Builder& probes)
            : probes_(probes) {}

        // The nodes that a run of `starts` runs: the starts and what they take,
        // through inputs and control inputs; a node of `fed` is not gone through.
        std::set<std::string> Needed(
            const tensorflow::GraphDef& def,
            const std::vector<std::string>& starts,
            const std::set<std::string>& fed
        ) const;

        // Adds to `graph` the debug ops of each output of the nodes of `names` that
        // `mode` takes, which write to `logdir` of the server, named
        // empiric_debug/<node>/<n>/summary and .../identity. `run` and `context`
        // are the ids of the run and of its graph. Throws tf::Error.
        Instrumented Instrument(
            TF_Graph* graph,
            const std::set<std::string>& names,
            int mode,
            const std::string& logdir,
            const std::string& run,
            const std::string& context
        ) const;

      private:
        static TF_Operation* Finish(TF_OperationDescription* description, const std::string& name);

        const ::empiric::inner::probe::Builder& probes_;
    };

}
