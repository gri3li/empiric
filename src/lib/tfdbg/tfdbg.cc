#include "tfdbg/tfdbg.h"

#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <deque>
#include <fcntl.h>
#include <filesystem>
#include <map>
#include <memory>
#include <pthread.h>
#include <stdexcept>
#include <sys/file.h>
#include <unistd.h>
#include <utility>

#include "definition/definition.h"
#include "tensorflow/core/lib/io/record_writer.h"
#include "tensorflow/core/platform/env.h"
#include "tensorflow/core/protobuf/debug_event.pb.h"
#include "tensorflow/core/util/debug_events_writer.h"
#include "tf/status.h"

namespace empiric::tfdbg {

namespace {

// TensorDebugMode of tensorflow/core/protobuf/debug_event.proto.
constexpr int kNoTensor = 1;
constexpr int kShape = 5;

// FNV-1a: the same in each build, as std::hash is not.
std::string Hash(const std::string& text) {
    uint64_t hash = 14695981039346656037ULL;
    for (const char c : text) {
        hash ^= static_cast<unsigned char>(c);
        hash *= 1099511628211ULL;
    }
    char hex[17];
    std::snprintf(hex, sizeof hex, "%016llx", static_cast<unsigned long long>(hash));
    return hex;
}

bool Floating(TF_DataType type) {
    return type == TF_HALF || type == TF_BFLOAT16 || type == TF_FLOAT || type == TF_DOUBLE;
}

bool Numeric(TF_DataType type) {
    switch (type) {
        case TF_INT8:
        case TF_INT16:
        case TF_INT32:
        case TF_INT64:
        case TF_UINT8:
        case TF_UINT16:
        case TF_UINT32:
        case TF_UINT64:
        case TF_BOOL:
            return true;
        default:
            return Floating(type);
    }
}

// Whether `mode` takes an output of `type`, as tfdbg of Python does.
bool Takes(int mode, TF_DataType type) {
    if (type >= 100 || type == TF_RESOURCE || type == TF_VARIANT) {
        return false; // a reference, or no tensor of values
    }
    if (mode == kNoTensor) {
        return true;
    }
    if (mode == kShape) {
        return Numeric(type);
    }
    return Floating(type);
}

// The ops of control flow: a debug op after one could be in a frame of a
// loop, which a target of a run cannot be.
bool ControlFlow(const std::string& op) {
    static const std::set<std::string> ops = {
        "Switch",
        "RefSwitch",
        "Merge",
        "RefMerge",
        "Enter",
        "RefEnter",
        "Exit",
        "RefExit",
        "NextIteration",
        "RefNextIteration",
        "LoopCond",
    };
    return ops.contains(op);
}

TF_Operation* Finish(TF_OperationDescription* description, const std::string& name) {
    tf::Status status;
    TF_Operation* op = TF_FinishOperation(description, status.get());
    status.Check(name);
    return op;
}

// The file of the lock of the writers of the main set, in the logdir.
constexpr char kLock[] = ".tfdbg.lock";

// The end of the prefix of the main set: tfdbg_events.<seconds>.empiric.
constexpr char kMain[] = ".empiric";

// An flock on a file, made if there is none.
class Lock {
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

// The prefix of the main set of `logdir`, "" when there is none yet.
std::string MainSet(const std::string& logdir) {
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

// Appends `events` to the file of records `path`, made if there is none.
template <class Check>
void Append(
    const std::string& path,
    const std::vector<tensorflow::DebugEvent>& events,
    const Check& check
) {
    std::unique_ptr<tensorflow::WritableFile> file;
    check(tensorflow::Env::Default()->NewAppendableFile(path, &file));
    tensorflow::io::RecordWriter writer(file.get());
    for (const tensorflow::DebugEvent& event : events) {
        check(writer.WriteRecord(event.SerializeAsString()));
    }
    check(writer.Close());
    check(file->Close());
}

} // namespace

const std::vector<Mode> kModes = {
    {"no-tensor", 1},
    {"curt-health", 2},
    {"concise-health", 3},
    {"full-health", 4},
    {"shape", 5},
};

const char kDefault[] = "full-health";

int ModeOf(const std::string& name) {
    std::string names;
    for (const Mode& mode : kModes) {
        if (name == mode.name) {
            return mode.value;
        }
        names += std::string(names.empty() ? "" : ", ") + mode.name;
    }
    throw std::invalid_argument(name + ": not a mode, such as " + names);
}

std::string RunId(const std::string& logdir) {
    return "empiric-" + Hash(logdir);
}

std::string ContextId() {
    const auto now = std::chrono::system_clock::now().time_since_epoch();
    return "empiric-" +
        Hash(std::to_string(getpid()) + "-" +
             std::to_string(std::chrono::duration_cast<std::chrono::nanoseconds>(now).count()));
}

std::set<std::string> Needed(
    const tensorflow::GraphDef& def,
    const std::vector<std::string>& starts,
    const std::set<std::string>& fed
) {
    std::map<std::string, const tensorflow::NodeDef*> nodes;
    for (const tensorflow::NodeDef& node : def.node()) {
        nodes[node.name()] = &node;
    }
    std::set<std::string> needed;
    std::deque<std::string> queue(starts.begin(), starts.end());
    while (!queue.empty()) {
        const std::string name = queue.front();
        queue.pop_front();
        const auto it = nodes.find(name);
        if (it == nodes.end() || !needed.insert(name).second || fed.contains(name)) {
            continue;
        }
        for (const std::string& input : it->second->input()) {
            queue.push_back(
                definition::InputNode(input.starts_with('^') ? input.substr(1) : input)
            );
        }
    }
    return needed;
}

Instrumented Instrument(
    TF_Graph* graph,
    const std::set<std::string>& names,
    int mode,
    const std::string& logdir,
    const std::string& run,
    const std::string& context
) {
    Instrumented result;
    const std::string url = "file://" + logdir;
    const char* urls[] = {url.c_str()};
    const size_t lengths[] = {url.size()};
    for (const std::string& name : names) {
        TF_Operation* op = TF_GraphOperationByName(graph, name.c_str());
        if (!op || ControlFlow(TF_OperationOpType(op))) {
            continue;
        }
        bool any = false;
        for (int slot = 0; slot < TF_OperationNumOutputs(op); ++slot) {
            const TF_Output output = {op, slot};
            if (!Takes(mode, TF_OperationOutputType(output))) {
                continue;
            }
            const std::string prefix = "empiric_debug/" + name + "/" + std::to_string(slot);
            TF_Output tensor = output;
            if (mode != kNoTensor) {
                const std::string summary = prefix + "/summary";
                TF_OperationDescription* d =
                    TF_NewOperation(graph, "DebugNumericSummaryV2", summary.c_str());
                TF_AddInput(d, output);
                TF_SetAttrType(d, "output_dtype", TF_DOUBLE);
                TF_SetAttrInt(d, "tensor_debug_mode", mode);
                TF_SetAttrInt(d, "tensor_id", result.tensors);
                tensor = {Finish(d, summary), 0};
            }
            const std::string identity = prefix + "/identity";
            TF_OperationDescription* d =
                TF_NewOperation(graph, "DebugIdentityV2", identity.c_str());
            TF_AddInput(d, tensor);
            TF_SetAttrString(d, "tfdbg_context_id", context.data(), context.size());
            TF_SetAttrString(d, "op_name", name.data(), name.size());
            TF_SetAttrInt(d, "output_slot", slot);
            TF_SetAttrInt(d, "tensor_debug_mode", mode);
            TF_SetAttrStringList(
                d,
                "debug_urls",
                reinterpret_cast<const void* const*>(urls),
                lengths,
                1
            );
            TF_SetAttrInt(d, "circular_buffer_size", -1);
            TF_SetAttrString(d, "tfdbg_run_id", run.data(), run.size());
            result.targets.push_back(Finish(d, identity));
            ++result.tensors;
            any = true;
        }
        if (any) {
            result.ops.push_back(name);
        }
    }
    return result;
}

void WriteGraph(
    const std::string& logdir,
    const std::string& run,
    const std::string& context,
    const tensorflow::GraphDef& def,
    TF_Graph* graph,
    const std::vector<std::string>& instrumented
) {
    const double now =
        std::chrono::duration<double>(std::chrono::system_clock::now().time_since_epoch()).count();
    const auto check = [&logdir](const absl::Status& status) {
        if (!status.ok()) {
            throw std::runtime_error(logdir + ": " + std::string(status.message()));
        }
    };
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
            Append(prefix + suffix, {}, check);
        }
        tensorflow::DebugEvent metadata;
        metadata.set_wall_time(now);
        metadata.mutable_debug_metadata()->set_tensorflow_version(TF_Version());
        metadata.mutable_debug_metadata()->set_file_version("debug.Event:3");
        metadata.mutable_debug_metadata()->set_tfdbg_run_id(run);
        // Last: a set is seen by its metadata, so it is seen whole.
        Append(prefix + ".metadata", {metadata}, check);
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
    Append(prefix + ".graphs", events, check);
}

Flusher::Flusher(std::string logdir)
    : logdir_(std::move(logdir)) {
    sigset_t all;
    sigset_t old;
    sigfillset(&all);
    pthread_sigmask(SIG_BLOCK, &all, &old);
    thread_ = std::thread([this] {
        std::unique_lock lock(mutex_);
        while (!stop_.wait_for(lock, std::chrono::seconds(1), [this] { return stopped_; })) {
            Flush();
        }
    });
    pthread_sigmask(SIG_SETMASK, &old, nullptr);
}

Flusher::~Flusher() {
    {
        const std::lock_guard lock(mutex_);
        stopped_ = true;
    }
    stop_.notify_one();
    thread_.join();
    Flush();
}

void Flusher::Flush() const {
    // None until the first debug op of a run on this server.
    tensorflow::tfdbg::DebugEventsWriter* writer = nullptr;
    if (tensorflow::tfdbg::DebugEventsWriter::LookUpDebugEventsWriter(logdir_, &writer).ok()) {
        writer->FlushExecutionFiles().IgnoreError();
        writer->FlushNonExecutionFiles().IgnoreError();
    }
}

} // namespace empiric::tfdbg
