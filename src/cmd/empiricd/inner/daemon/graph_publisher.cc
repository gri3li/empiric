#include "cmd/empiricd/inner/daemon/graph_publisher.h"

#include <chrono>
#include <exception>
#include <stdexcept>
#include <string>
#include <system_error>
#include <utility>

#include "tensorflow/core/util/event.pb.h"
#include "tensorflow/core/util/events_writer.h"

namespace empiric::cmd::empiricd::inner::daemon {

    GraphPublisher::GraphPublisher(
        const std::filesystem::path& logdir,
        const ::empiric::inner::events::Reader& events,
        const ::empiric::inner::definition::BinaryFormatter& formatter,
        const ::empiric::inner::log::Logger& logger
    )
        : dir_(logdir / kGraphRun)
        , events_(events)
        , formatter_(formatter)
        , logger_(logger) {}

    GraphPublisher::~GraphPublisher() = default;

    void GraphPublisher::Publish(const tensorflow::GraphDef& def) {
        try {
            Write(def);
        } catch (const std::exception& error) {
            logger_.Warning(std::string("the graph for TensorBoard: ") + error.what());
        }
    }

    void GraphPublisher::Write(const tensorflow::GraphDef& def) {
        std::string bytes = formatter_.Graph(def);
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
            step_ = NextStep();
            writer_ = std::make_unique<tensorflow::EventsWriter>((dir_ / "events").string());
            // The name has the time in seconds and the host, then this: the time in
            // nanoseconds, so that an empiricd started again in the same second makes a
            // file of its own, whose name comes after. TensorBoard and events::Reader
            // read the files by their names; a pid would not do, 10000 comes before 9999.
            const auto now = std::chrono::duration_cast<std::chrono::nanoseconds>(
                std::chrono::system_clock::now().time_since_epoch()
            );
            if (const auto status = writer_->InitWithSuffix("." + std::to_string(now.count()));
                !status.ok()) {
                writer_.reset();
                throw std::runtime_error(dir_.string() + ": " + std::string(status.message()));
            }
        }
        tensorflow::Event event;
        event.set_wall_time(
            std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch())
                .count()
        );
        event.set_step(step_++);
        event.set_graph_def(bytes);
        writer_->WriteEvent(event);
        if (const auto status = writer_->Flush(); !status.ok()) {
            throw std::runtime_error(dir_.string() + ": " + std::string(status.message()));
        }
        last_ = std::move(bytes);
    }

    int64_t GraphPublisher::NextStep() const {
        try {
            for (const ::empiric::inner::events::Tag& tag : events_.Read(dir_)) {
                if (tag.kind == "graph") {
                    return tag.to + 1;
                }
            }
        } catch (const std::runtime_error&) {
            return 0; // unread: from 0, as the first
        }

        return 0;
    }

}
