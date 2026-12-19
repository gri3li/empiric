#include "events/events.h"

#include <chrono>
#include <iterator>
#include <stdexcept>
#include <system_error>
#include <unistd.h>
#include <utility>

#include "definition/times.h"
#include "events/read.h"
#include "google/protobuf/io/coded_stream.h"
#include "google/protobuf/io/zero_copy_stream_impl_lite.h"
#include "tensorflow/core/util/event.pb.h"
#include "tensorflow/core/util/events_writer.h"

namespace empiric::events {

const char kGraphRun[] = "graph";

namespace {

// The graph without the times of its nodes, which change at a touch and say
// nothing of what it computes.
std::string Serialized(const tensorflow::GraphDef& def) {
    tensorflow::GraphDef shown = def;
    for (tensorflow::NodeDef& node : *shown.mutable_node()) {
        auto& attrs = *node.mutable_attr();
        for (auto it = attrs.begin(); it != attrs.end();) {
            it = definition::IsTime(it->first) ? attrs.erase(it) : std::next(it);
        }
    }
    std::string bytes;
    // Deterministic, so that the same graph gives the same bytes.
    google::protobuf::io::StringOutputStream stream(&bytes);
    google::protobuf::io::CodedOutputStream coded(&stream);
    coded.SetSerializationDeterministic(true);
    shown.SerializeToCodedStream(&coded);
    coded.Trim();
    return bytes;
}

// The step after the last graph in `dir`, written by an empiricd before; 0
// for none, or for files that cannot be read: a graph is still written.
int64_t NextStep(const std::filesystem::path& dir) {
    try {
        for (const Tag& tag : Tags(dir)) {
            if (tag.kind == "graph") {
                return tag.to + 1;
            }
        }
    } catch (const std::runtime_error&) {
        return 0; // unread: from 0, as the first
    }
    return 0;
}

} // namespace

GraphWriter::GraphWriter(std::filesystem::path dir)
    : dir_(std::move(dir)) {}

GraphWriter::~GraphWriter() = default;

void GraphWriter::Write(const tensorflow::GraphDef& def) {
    std::string bytes = Serialized(def);
    const std::lock_guard lock(mutex_);
    if (writer_ && bytes == last_) {
        return;
    }
    if (!writer_) {
        std::error_code error;
        std::filesystem::create_directories(dir_, error);
        if (error) {
            throw std::runtime_error(dir_.string() + ": " + error.message());
        }
        // After the steps of an empiricd before: TensorBoard drops the
        // points after a step that goes back.
        step_ = NextStep(dir_);
        writer_ = std::make_unique<tensorflow::EventsWriter>((dir_ / "events").string());
        // The name has the time in seconds and the host: the pid too, so that
        // an empiricd started again in the same second makes a file of its
        // own, not one over that of the last.
        if (const auto status = writer_->InitWithSuffix("." + std::to_string(getpid()));
            !status.ok()) {
            writer_.reset();
            throw std::runtime_error(dir_.string() + ": " + std::string(status.message()));
        }
    }
    tensorflow::Event event;
    event.set_wall_time(
        std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count()
    );
    event.set_step(step_++);
    event.set_graph_def(bytes);
    writer_->WriteEvent(event);
    if (const auto status = writer_->Flush(); !status.ok()) {
        throw std::runtime_error(dir_.string() + ": " + std::string(status.message()));
    }
    last_ = std::move(bytes);
}

} // namespace empiric::events
