#include "graph/graph.h"

#include <unistd.h>

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <stdexcept>

#include "tsl/platform/env.h"

namespace tfvfs::graph {
namespace {

bool IsText(const std::string& path) {
    return path.size() >= 6 && path.compare(path.size() - 6, 6, ".pbtxt") == 0;
}

} // namespace

void Load(Graph& graph, const std::string& path) {
    const bool text = IsText(path);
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

void Save(const tensorflow::GraphDef& def, const std::string& path) {
    const std::string temporary = path + ".tmp-" + std::to_string(getpid());
    tsl::Env* env = tsl::Env::Default();
    const absl::Status status = IsText(path) ? tsl::WriteTextProto(env, temporary, def)
                                             : tsl::WriteBinaryProto(env, temporary, def);
    if (!status.ok()) {
        std::remove(temporary.c_str());
        throw std::runtime_error(std::string(status.message()));
    }
    if (std::rename(temporary.c_str(), path.c_str()) != 0) {
        const std::string error = std::strerror(errno);
        std::remove(temporary.c_str());
        throw std::runtime_error(path + ": " + error);
    }
}

bool IsScope(const NodeIndex& nodes, const std::string& name) {
    if (name.empty()) {
        return true;
    }
    const std::string prefix = name + "/";
    const auto it = nodes.lower_bound(prefix);
    return it != nodes.end() && it->first.compare(0, prefix.size(), prefix) == 0;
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
