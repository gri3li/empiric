// The graph for TensorBoard, in <logdir>/graph, a run of its own, at the load
// and after each save. It is not the truth, the graph file is: an error of it
// is only a warning. The runs write the rest, by the summary ops of the graph.
//
// It writes to one file of events for its whole life, each graph at the next
// step, after the steps of the files there; TensorBoard shows the last. A graph
// the same as the last written, but for the times of its nodes, is not written
// again. The directory and the file are made at the first write.
#pragma once

#include <cstdint>
#include <filesystem>
#include <memory>
#include <mutex>
#include <string>

#include "inner/events/reader.h"
#include "inner/log/logger.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace tensorflow {

    class EventsWriter;

}

namespace empiric::cmd::empiricd::inner::daemon {

    class GraphPublisher {
      public:
        // `events` and `logger` must outlive the publisher.
        GraphPublisher(
            const std::filesystem::path& logdir,
            const ::empiric::inner::events::Reader& events,
            const ::empiric::inner::log::Logger& logger
        );
        ~GraphPublisher();

        GraphPublisher(const GraphPublisher&) = delete;
        GraphPublisher& operator=(const GraphPublisher&) = delete;

        void Publish(const tensorflow::GraphDef& def);

      private:
        // The run of TensorBoard that has the graph.
        static constexpr const char* kGraphRun = "graph";

        // The graph without the times of its nodes, which change at a touch and say
        // nothing of what it computes.
        static std::string Serialized(const tensorflow::GraphDef& def);

        // The step after the last graph in the directory, written by an empiricd
        // before; 0 for none, or for files that cannot be read: a graph is still
        // written.
        int64_t NextStep() const;

        // Throws std::runtime_error that names the directory.
        void Write(const tensorflow::GraphDef& def);

        const std::filesystem::path dir_;
        const ::empiric::inner::events::Reader& events_;
        const ::empiric::inner::log::Logger& logger_;
        std::mutex mutex_;
        std::unique_ptr<tensorflow::EventsWriter> writer_;
        int64_t step_ = 0;
        std::string last_; // the last graph written, serialized
    };

}
