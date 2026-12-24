#include "cmd/empiric/handlers/node/inner/run_graph_writer.h"

#include <cerrno>
#include <chrono>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <sys/file.h>
#include <system_error>
#include <unistd.h>

#include "tensorflow/core/lib/io/record_writer.h"
#include "tensorflow/core/platform/env.h"

namespace empiric::cmd::empiric::handlers::node {

    class RunGraphWriter::Lock {
      public:
        explicit Lock(const std::string& path)
            : fd_(::open(path.c_str(), O_RDWR | O_CREAT | O_CLOEXEC, 0644)) {
            if (fd_ < 0) {
                throw std::runtime_error(path + ": " + std::strerror(errno));
            }
            while (::flock(fd_, LOCK_EX) != 0 && errno == EINTR) {
            }
        }

        ~Lock() { ::close(fd_); }

        Lock(const Lock&) = delete;
        Lock& operator=(const Lock&) = delete;

      private:
        int fd_;
    };

    void RunGraphWriter::Write(
        const std::string& logdir,
        const std::string& run,
        const std::string& context,
        const tensorflow::GraphDef& def,
        TF_Graph* graph,
        const std::vector<std::string>& instrumented
    ) const {
        const double now = std::chrono::duration<double>(
                               std::chrono::system_clock::now().time_since_epoch()
        )
                               .count();
        // One writer at a time, of the clients of this logdir.
        const Lock lock(logdir + "/" + kLock);

        std::string prefix = MainSet(logdir);
        if (prefix.empty()) {
            // The main set, made once: the reader takes the graphs only from the
            // set of the first metadata, and it is first as the servers write
            // only after it.
            prefix = logdir + "/tfdbg_events." + std::to_string(static_cast<int64_t>(now)) + kMain;
            for (const char* suffix :
                 {".graphs",
                  ".source_files",
                  ".stack_frames",
                  ".execution",
                  ".graph_execution_traces"}) {
                Append(logdir, prefix + suffix, {});
            }
            tensorflow::DebugEvent metadata;
            metadata.set_wall_time(now);
            metadata.mutable_debug_metadata()->set_tensorflow_version(TF_Version());
            metadata.mutable_debug_metadata()->set_file_version("debug.Event:3");
            metadata.mutable_debug_metadata()->set_tfdbg_run_id(run);
            // Last: a set is seen by its metadata, so it is seen whole.
            Append(logdir, prefix + ".metadata", {metadata});
        }

        // The graph first: the reader takes the ops into the graph of their id.
        std::vector<tensorflow::DebugEvent> events;
        tensorflow::DebugEvent& debugged = events.emplace_back();
        debugged.set_wall_time(now);
        tensorflow::DebuggedGraph* graph_of = debugged.mutable_debugged_graph();
        graph_of->set_graph_id(context);
        graph_of->set_graph_name("empiric");
        for (const std::string& name : instrumented) {
            graph_of->add_instrumented_ops(name);
        }
        graph_of->set_original_graph_def(def.SerializeAsString());
        for (const tensorflow::NodeDef& node : def.node()) {
            tensorflow::DebugEvent& event = events.emplace_back();
            event.set_wall_time(now);
            tensorflow::GraphOpCreation* creation = event.mutable_graph_op_creation();
            creation->set_op_type(node.op());
            creation->set_op_name(node.name());
            creation->set_graph_name("empiric");
            creation->set_graph_id(context);
            creation->set_device_name(node.device());
            for (const std::string& input : node.input()) {
                if (!input.starts_with('^')) {
                    creation->add_input_names(
                        input.find(':') == std::string::npos ? input + ":0" : input
                    );
                }
            }
            TF_Operation* op = TF_GraphOperationByName(graph, node.name().c_str());
            creation->set_num_outputs(op ? TF_OperationNumOutputs(op) : 0);
        }
        Append(logdir, prefix + ".graphs", events);
    }

    std::string RunGraphWriter::MainSet(const std::string& logdir) {
        const std::string end = std::string(kMain) + ".metadata";
        std::error_code error;
        for (const auto& entry : std::filesystem::directory_iterator(logdir, error)) {
            const std::string name = entry.path().filename().string();
            if (name.starts_with("tfdbg_events.") && name.ends_with(end)) {
                const std::string path = entry.path().string();

                return path.substr(0, path.size() - std::string(".metadata").size());
            }
        }

        return "";
    }

    void RunGraphWriter::Append(
        const std::string& logdir,
        const std::string& path,
        const std::vector<tensorflow::DebugEvent>& events
    ) {
        std::unique_ptr<tensorflow::WritableFile> file;
        Check(logdir, tensorflow::Env::Default()->NewAppendableFile(path, &file));
        tensorflow::io::RecordWriter writer(file.get());
        for (const tensorflow::DebugEvent& event : events) {
            Check(logdir, writer.WriteRecord(event.SerializeAsString()));
        }
        Check(logdir, writer.Close());
        Check(logdir, file->Close());
    }

    void RunGraphWriter::Check(const std::string& logdir, const absl::Status& status) {
        if (!status.ok()) {
            throw std::runtime_error(logdir + ": " + std::string(status.message()));
        }
    }

}
