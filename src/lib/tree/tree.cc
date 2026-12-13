#include "tree/tree.h"

#include <set>

#include "google/protobuf/text_format.h"
#include "layout/layout.h"

namespace tfvfs::tree {
namespace {

using graph::Graph;
using graph::NodeIndex;
using layout::Kind;

// A message as in a .pbtxt.
std::string Text(const google::protobuf::Message& message) {
    std::string text;
    google::protobuf::TextFormat::PrintToString(message, &text);
    return text;
}

Entry Dir(std::vector<std::string> names = {}) {
    return {S_IFDIR | 0555, "", std::move(names)};
}

Entry File(std::string text) {
    return {S_IFREG | 0444, std::move(text), {}};
}

bool StartsWith(const std::string& text, const std::string& start) {
    return text.compare(0, start.size(), start) == 0;
}

// Whether `name` is a scope of `nodes`: some node is in it, such as
// "dense/MatMul" in "dense". "" is the area itself.
bool IsScope(const NodeIndex& nodes, const std::string& name) {
    if (name.empty()) {
        return true;
    }
    const auto it = nodes.lower_bound(name + "/");
    return it != nodes.end() && StartsWith(it->first, name + "/");
}

// What is right in the scope: "mul.pbtxt" for a node, "layer" for a scope.
// A node and a scope may have one name: "dense.pbtxt" and "dense".
std::vector<std::string> ScopeNames(const NodeIndex& nodes, const std::string& scope) {
    const std::string prefix = scope.empty() ? "" : scope + "/";
    std::set<std::string> names;
    for (auto it = nodes.lower_bound(prefix); it != nodes.end() && StartsWith(it->first, prefix);
         ++it) {
        const std::string rest = it->first.substr(prefix.size());
        const size_t slash = rest.find('/');
        names.insert(slash == std::string::npos ? layout::NodeFile(rest) : rest.substr(0, slash));
    }
    return {names.begin(), names.end()};
}

} // namespace

std::optional<Entry> Resolve(const Graph& graph, const std::string& path, bool list) {
    const std::optional<layout::Location> location = layout::Parse(path);
    if (!location) {
        return std::nullopt;
    }
    switch (location->kind) {
    case Kind::kRoot:
        return Dir({"functions", "graph.pbtxt", "nodes"});
    case Kind::kGraph:
        return File(Text(graph.def));
    case Kind::kFunctions: {
        std::set<std::string> names;
        for (const auto& [name, function] : graph.functions) {
            names.insert(name);
            names.insert(layout::NodeFile(name));
        }
        return Dir(list ? std::vector<std::string>(names.begin(), names.end())
                        : std::vector<std::string>{});
    }
    case Kind::kFunction: {
        const auto it = graph.functions.find(location->function);
        if (it == graph.functions.end()) {
            return std::nullopt;
        }
        // Without its body, which is in functions/<f>/.
        tensorflow::FunctionDef def = *it->second.def;
        def.clear_node_def();
        return File(Text(def));
    }
    case Kind::kScope:
    case Kind::kNode:
        break;
    }

    const NodeIndex* nodes = &graph.nodes;
    if (!location->function.empty()) {
        const auto it = graph.functions.find(location->function);
        if (it == graph.functions.end()) {
            return std::nullopt;
        }
        nodes = &it->second.nodes;
    }
    if (location->kind == Kind::kNode) {
        const auto it = nodes->find(location->name);
        if (it == nodes->end()) {
            return std::nullopt;
        }
        return File(Text(*it->second));
    }
    if (!IsScope(*nodes, location->name)) {
        return std::nullopt;
    }
    return Dir(list ? ScopeNames(*nodes, location->name) : std::vector<std::string>{});
}

} // namespace tfvfs::tree
