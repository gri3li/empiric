#include "graph/graph.h"

#include <stdexcept>

#include "tsl/platform/env.h"

namespace tfvfs::graph {

void Load(Graph& graph, const std::string& path) {
    const bool text = path.size() >= 6 && path.compare(path.size() - 6, 6, ".pbtxt") == 0;
    tsl::Env* env = tsl::Env::Default();
    const absl::Status status = text ? tsl::ReadTextProto(env, path, &graph.def)
                                     : tsl::ReadBinaryProto(env, path, &graph.def);
    if (!status.ok()) {
        throw std::runtime_error(std::string(status.message()));
    }
    Reindex(graph);
}

void Reindex(Graph& graph) {
    graph.nodes.clear();
    for (const tensorflow::NodeDef& node : graph.def.node()) {
        graph.nodes[node.name()] = &node;
    }
    graph.functions.clear();
    for (const tensorflow::FunctionDef& function : graph.def.library().function()) {
        FunctionIndex& index = graph.functions[function.signature().name()];
        index.def = &function;
        for (const tensorflow::NodeDef& node : function.node_def()) {
            index.nodes[node.name()] = &node;
        }
    }
}

std::string InputNode(const std::string& input) {
    const size_t begin = !input.empty() && input[0] == '^' ? 1 : 0;
    const size_t colon = input.find(':', begin);
    return input.substr(begin, colon == std::string::npos ? colon : colon - begin);
}

bool IsArgument(const std::string& input) {
    return !input.empty() && input[0] != '^' && input.find(':') == std::string::npos;
}

} // namespace tfvfs::graph
