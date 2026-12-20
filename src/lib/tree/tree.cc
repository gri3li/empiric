#include "tree/tree.h"

#include <algorithm>
#include <set>

#include "definition/text.h"
#include "definition/times.h"
#include "layout/layout.h"

namespace empiric::tree {
namespace {

using definition::Graph;
using definition::NodeIndex;
using layout::Kind;

// What can be changed is writable: the nodes, of the graph and of the bodies,
// their scopes, library/ and its functions, and graph.pbtxt. The root is not.
Entry Dir(bool writable, std::vector<std::string> names = {}) {
    return {static_cast<mode_t>(S_IFDIR | (writable ? 0755 : 0555)), "", std::move(names)};
}

Entry File(bool writable, std::string text) {
    return {static_cast<mode_t>(S_IFREG | (writable ? 0644 : 0444)), std::move(text), {}};
}

// A node of nodes/: writable, and run by its first line, the shebang, which a
// blank line parts from the rest.
Entry Runnable(const tensorflow::NodeDef& node) {
    return {
        static_cast<mode_t>(S_IFREG | 0755),
        layout::kShebang + std::string("\n") + definition::NodeText(node),
        {}
    };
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

namespace {

// The entry of `location`, without its times; a node gets its own.
std::optional<Entry>
Untimed(const Graph& graph, const Info& info, const layout::Location* location, bool list) {
    switch (location->kind) {
        case Kind::kRoot:
            return Dir(false, {layout::kInfo, "graph.pbtxt", "library", "nodes", "resources"});
        case Kind::kGraph:
            return File(true, definition::GraphText(graph.def));
        case Kind::kInfo:
            return Dir(false, {"logdir", "server"});
        case Kind::kServer:
            return File(false, info.server + "\n");
        case Kind::kLogdir:
            return File(false, info.logdir + "\n");
        case Kind::kLibrary: {
            std::set<std::string> names;
            for (const auto& [name, function] : graph.functions) {
                names.insert(name);
            }
            return Dir(
                true,
                list ? std::vector<std::string>(names.begin(), names.end())
                     : std::vector<std::string>{}
            );
        }
        case Kind::kFunctionDir:
            if (!graph.functions.contains(location->function)) {
                return std::nullopt;
            }
            return Dir(true, {layout::kFunctionFile, "nodes"});
        case Kind::kFunction: {
            const auto it = graph.functions.find(location->function);
            if (it == graph.functions.end()) {
                return std::nullopt;
            }
            // Without its body, which is in library/<f>/nodes/.
            tensorflow::FunctionDef def = *it->second.def;
            def.clear_node_def();
            return File(true, definition::MessageText(def));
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
        Entry entry = location->function.empty() ? Runnable(*it->second)
                                                 : File(true, definition::NodeText(*it->second));
        const definition::Times times = definition::TimesOf(*it->second, graph.loaded);
        entry.mtime = times.modify;
        entry.ctime = times.change;
        return entry;
    }
    // nodes/tmp/, of the temporary nodes, is always there, with no node to
    // keep it: the structure of the tree tells that they can be.
    const bool graph_area = location->function.empty();
    const bool temporary = graph_area && location->name == layout::kTemporary;
    if (!temporary && !definition::IsScope(*nodes, location->name)) {
        return std::nullopt;
    }
    std::vector<std::string> names;
    if (list) {
        names = ScopeNames(*nodes, location->name);
        if (graph_area && location->name.empty()) {
            const auto at = std::lower_bound(names.begin(), names.end(), layout::kTemporary);
            if (at == names.end() || *at != layout::kTemporary) {
                names.insert(at, layout::kTemporary);
            }
        }
    }
    return Dir(true, names);
}

} // namespace

std::optional<Entry>
Resolve(const Graph& graph, const Info& info, const std::string& path, bool list) {
    const std::optional<layout::Location> location = layout::Parse(path);
    if (!location) {
        return std::nullopt;
    }
    std::optional<Entry> entry = Untimed(graph, info, &*location, list);
    if (!entry || location->kind == Kind::kNode) {
        return entry;
    }
    const bool of_graph = location->kind == Kind::kRoot || location->kind == Kind::kGraph ||
        location->kind == Kind::kScope || location->kind == Kind::kLibrary ||
        location->kind == Kind::kFunctionDir || location->kind == Kind::kFunction;
    entry->mtime = of_graph ? graph.changed : graph.loaded;
    entry->ctime = entry->mtime;
    return entry;
}

} // namespace empiric::tree
