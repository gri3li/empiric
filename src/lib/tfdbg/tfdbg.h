// The dumps of Debugger V2 of TensorBoard for a run: debug ops added to the
// graph of the run, which write a summary of each tensor on the server, and
// the graph itself, which the client writes. Both go to the root of the
// logdir of the mount, where the plugin reads them.

#pragma once

#include <condition_variable>
#include <mutex>
#include <set>
#include <string>
#include <thread>
#include <vector>

#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::tfdbg {

// The mode of --debug when it has no value, of probe::Mode::kModes. Those are the
// modes of --debug: FULL_TENSOR is not one, and the plugin of TensorBoard
// would deadlock on its traces.
extern const char kDefault[];

// The id of the run of Debugger V2 of a logdir: the same for each run and
// each empiricd of the graph, so that the plugin reads their files as one run.
std::string RunId(const std::string& logdir);

// A new id of the graph of a run, its "context": one of its own, so that
// each run is a graph of its own in the plugin.
std::string ContextId();

// The nodes that a run of `starts` runs: the starts and what they take,
// through inputs and control inputs; a node of `fed` is not gone through.
std::set<std::string> Needed(
    const tensorflow::GraphDef& def,
    const std::vector<std::string>& starts,
    const std::set<std::string>& fed
);

// The debug ops of the run, added to its graph.
struct Instrumented {
    std::vector<TF_Operation*> targets; // to run with the run
    std::vector<std::string> ops; // the nodes of the tensors written
    int tensors = 0;
};

// Adds to `graph` a probe (probe.h) for each output of the nodes of `names`
// that `mode` takes, and a DebugIdentityV2 after it, which writes the sum to
// `logdir` of the server: empiric_debug/<node>/<n>/summary and .../identity.
// What probe::Builder::Takes() refuses is left out. Throws tf::Error.
Instrumented Instrument(
    TF_Graph* graph,
    const std::set<std::string>& names,
    int mode,
    const std::string& logdir,
    const std::string& run,
    const std::string& context
);

// Writes the graph of the run to `logdir`: a DebuggedGraph `context` and a
// GraphOpCreation for each node of `def`, as the plugin needs them to show
// the tensors of the debug ops. Throws std::runtime_error that names logdir.
void WriteGraph(
    const std::string& logdir,
    const std::string& run,
    const std::string& context,
    const tensorflow::GraphDef& def,
    TF_Graph* graph,
    const std::vector<std::string>& instrumented
);

// For the server: writes to disk what the debug ops of the runs on it wrote
// to `logdir`, each second and at its end, so that TensorBoard sees each run
// soon. The writer of TensorFlow keeps them in a buffer until a flush, which
// the debug ops do not do, or until the process ends. A thread of its own,
// with the signals blocked: they go to the loop of FUSE.
class Flusher {
public:
    explicit Flusher(std::string logdir);
    ~Flusher();

    Flusher(const Flusher&) = delete;
    Flusher& operator=(const Flusher&) = delete;

private:
    void Flush() const;

    const std::string logdir_;
    std::mutex mutex_;
    std::condition_variable stop_;
    bool stopped_ = false;
    std::thread thread_;
};

} // namespace empiric::tfdbg
