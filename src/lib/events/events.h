// The events of TensorBoard that empiric writes: the graph of a mount, for the
// tab Graphs. The runs write the rest, by the summary ops of the graph.

#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace tensorflow {

class EventsWriter;

} // namespace tensorflow

namespace empiric::events {

// The run of TensorBoard that has the graph: <logdir>/graph.
extern const char kGraphRun[];

// Writes a graph as an event, to one file of events in `dir` for its whole
// life, each at the next step, after the steps of the files there; TensorBoard
// shows the last. A graph the same as
// the last written, but for the times of its nodes, is not written again.
// Makes `dir` and its file at the first write.
class GraphWriter {
public:
    explicit GraphWriter(std::filesystem::path dir);
    ~GraphWriter();

    GraphWriter(const GraphWriter&) = delete;
    GraphWriter& operator=(const GraphWriter&) = delete;

    // Throws std::runtime_error that names the directory.
    void Write(const tensorflow::GraphDef& def);

private:
    const std::filesystem::path dir_;
    std::mutex mutex_;
    std::unique_ptr<tensorflow::EventsWriter> writer_;
    int64_t step_ = 0;
    std::string last_; // the last graph written, serialized
};

} // namespace empiric::events
