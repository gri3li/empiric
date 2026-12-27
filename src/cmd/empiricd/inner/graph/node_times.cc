#include "cmd/empiricd/inner/graph/node_times.h"

#include <chrono>

#include "google/protobuf/io/coded_stream.h"
#include "google/protobuf/io/zero_copy_stream_impl_lite.h"

namespace empiric::cmd::empiricd::inner::graph {

    int64_t NodeTimes::Now() {
        return std::chrono::duration_cast<std::chrono::nanoseconds>(
                   std::chrono::system_clock::now().time_since_epoch()
        )
            .count();
    }

    std::optional<int64_t> NodeTimes::Find(
        const std::string& name,
        const std::string& function
    ) const {
        const auto it = times_.find({function, name});

        return it == times_.end() ? std::nullopt : std::optional(it->second);
    }

    void NodeTimes::Set(const std::string& name, const std::string& function, int64_t time) {
        times_[{function, name}] = time;
    }

    void NodeTimes::Update(
        const tensorflow::GraphDef& before,
        const tensorflow::GraphDef& next,
        int64_t now
    ) {
        Times times;
        UpdateArea(before.node(), next.node(), "", now, times);
        std::map<std::string, const tensorflow::FunctionDef*> old;
        for (const tensorflow::FunctionDef& function : before.library().function()) {
            old[function.signature().name()] = &function;
        }
        const Nodes none;
        for (const tensorflow::FunctionDef& function : next.library().function()) {
            const std::string& name = function.signature().name();
            const auto it = old.find(name);
            UpdateArea(
                it == old.end() ? none : it->second->node_def(),
                function.node_def(),
                name,
                now,
                times
            );
        }
        times_ = std::move(times);
    }

    std::string NodeTimes::Content(const tensorflow::NodeDef& node) {
        std::string bytes;
        {
            google::protobuf::io::StringOutputStream stream(&bytes);
            google::protobuf::io::CodedOutputStream coded(&stream);
            coded.SetSerializationDeterministic(true);
            node.SerializeToCodedStream(&coded);
        }

        return bytes;
    }

    void NodeTimes::UpdateArea(
        const Nodes& before,
        const Nodes& next,
        const std::string& function,
        int64_t now,
        Times& times
    ) const {
        std::map<std::string, const tensorflow::NodeDef*> old;
        for (const tensorflow::NodeDef& node : before) {
            old[node.name()] = &node;
        }
        for (const tensorflow::NodeDef& node : next) {
            const auto it = old.find(node.name());
            if (it == old.end() || Content(node) != Content(*it->second)) {
                times[{function, node.name()}] = now;
            } else if (const std::optional<int64_t> time = Find(node.name(), function)) {
                times[{function, node.name()}] = *time;
            }
        }
    }

}
