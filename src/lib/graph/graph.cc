#include "graph/graph.h"

#include <map>
#include <stdexcept>

#include "google/protobuf/text_format.h"
#include "tensorflow/core/framework/attr_value.pb_text.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tsl/platform/env.h"

namespace tfvfs {

namespace {

bool EndsWith(const std::string& text, const std::string& end) {
    return text.size() >= end.size() &&
           text.compare(text.size() - end.size(), end.size(), end) == 0;
}

} // namespace

std::vector<Node> LoadGraph(const std::string& path) {
    tensorflow::GraphDef graph;
    tsl::Env* env = tsl::Env::Default();
    const absl::Status status = EndsWith(path, ".pbtxt")
                                    ? tsl::ReadTextProto(env, path, &graph)
                                    : tsl::ReadBinaryProto(env, path, &graph);
    if (!status.ok()) {
        throw std::runtime_error(std::string(status.message()));
    }
    std::vector<Node> nodes;
    for (const tensorflow::NodeDef& def : graph.node()) {
        Node node;
        node.name = def.name();
        node.op = def.op();
        // The map of the NodeDef has no order.
        const std::map<std::string, tensorflow::AttrValue> attrs(
            def.attr().begin(), def.attr().end());
        for (const auto& [name, value] : attrs) {
            node.attrs.emplace_back(name, tensorflow::ProtoShortDebugString(value));
        }
        node.inputs.assign(def.input().begin(), def.input().end());
        google::protobuf::TextFormat::PrintToString(def, &node.definition);
        nodes.push_back(std::move(node));
    }
    return nodes;
}

std::string InputNode(const std::string& input) {
    const size_t begin = !input.empty() && input[0] == '^' ? 1 : 0;
    const size_t colon = input.find(':', begin);
    return input.substr(begin, colon == std::string::npos ? colon : colon - begin);
}

} // namespace tfvfs
