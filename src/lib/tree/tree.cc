#include "tree/tree.h"

#include <set>

#include "definition/text.h"
#include "google/protobuf/text_format.h"
#include "layout/layout.h"

namespace empiric::tree {
namespace {

using definition::Graph;
using definition::NodeIndex;
using layout::Kind;

// A message as in a .pbtxt.
std::string Text(const google::protobuf::Message& message) {
    std::string text;
    google::protobuf::TextFormat::PrintToString(message, &text);
    return text;
}

// What can be changed is writable: the nodes of the graph, its scopes, and
// graph.pbtxt. The root and the functions are not.
Entry Dir(bool writable, std::vector<std::string> names = {}) {
    return {static_cast<mode_t>(S_IFDIR | (writable ? 0755 : 0555)), "", std::move(names)};
}

Entry File(bool writable, std::string text) {
    return {static_cast<mode_t>(S_IFREG | (writable ? 0644 : 0444)), std::move(text), {}};
}

// A node of nodes/: writable, and run by its first line, the shebang.
Entry Runnable(const tensorflow::NodeDef& node) {
    return {static_cast<mode_t>(S_IFREG | 0755), layout::kShebang + definition::NodeText(node), {}};
}

// What is right in the scope: "mul.pbtxt" for a node, "layer" for a scope.
// A node and a scope may have one name: "dense.pbtxt" and "dense".
std::vector<std::string> ScopeNames(const NodeIndex& nodes, const std::string& scope) {
    const std::string prefix = scope.empty() ? "" : scope + "/";
    std::set<std::string> names;
    for (auto it = nodes.lower_bound(prefix); it != nodes.end() && it->first.starts_with(prefix);
         ++it) {
        const std::string rest = it->first.substr(prefix.size());
        const size_t slash = rest.find('/');
        names.insert(slash == std::string::npos ? layout::NodeFile(rest) : rest.substr(0, slash));
    }
    return {names.begin(), names.end()};
}

// An entry of resources/: a scope of resources, or a resource, whose file is
// empty here, since its value is of the resources, not of the definition. A scope wins
// over a resource of its name.
std::optional<Entry> Resource(const Graph& graph, const std::string& name, bool list) {
    if (definition::IsScope(graph.declarations, name)) {
        std::vector<std::string> names;
        if (list) {
            const std::string prefix = name.empty() ? "" : name + "/";
            std::set<std::string> unique;
            for (auto it = graph.declarations.lower_bound(prefix);
                 it != graph.declarations.end() && it->first.starts_with(prefix);
                 ++it) {
                const std::string rest = it->first.substr(prefix.size());
                unique.insert(rest.substr(0, rest.find('/')));
            }
            names.assign(unique.begin(), unique.end());
        }
        return Dir(false, std::move(names));
    }
    if (graph.declarations.contains(name)) {
        return File(false, "");
    }
    return std::nullopt;
}

} // namespace

std::optional<Entry>
Resolve(const Graph& graph, const std::string& server, const std::string& path, bool list) {
    const std::optional<layout::Location> location = layout::Parse(path);
    if (!location) {
        return std::nullopt;
    }
    switch (location->kind) {
        case Kind::kRoot:
            return Dir(false, {"functions", "graph.pbtxt", "nodes", "resources", "server"});
        case Kind::kGraph:
            return File(true, definition::GraphText(graph.def));
        case Kind::kServer:
            return File(false, server + "\n");
        case Kind::kFunctions: {
            std::set<std::string> names;
            for (const auto& [name, function] : graph.functions) {
                names.insert(name);
                names.insert(layout::NodeFile(name));
            }
            return Dir(
                false,
                list ? std::vector<std::string>(names.begin(), names.end())
                     : std::vector<std::string>{}
            );
        }
        case Kind::kFunction: {
            const auto it = graph.functions.find(location->function);
            if (it == graph.functions.end()) {
                return std::nullopt;
            }
            // Without its body, which is in functions/<f>/.
            tensorflow::FunctionDef def = *it->second.def;
            def.clear_node_def();
            return File(false, Text(def));
        }
        case Kind::kResources:
            return Resource(graph, location->name, list);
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
        // A node of a function is not run alone.
        return location->function.empty() ? Runnable(*it->second)
                                          : File(false, definition::NodeText(*it->second));
    }
    if (!definition::IsScope(*nodes, location->name)) {
        return std::nullopt;
    }
    return Dir(
        location->function.empty(),
        list ? ScopeNames(*nodes, location->name) : std::vector<std::string>{}
    );
}

} // namespace empiric::tree
