#include "cmd/empiricd/inner/files/tree_builder.h"

#include <set>

#include "inner/definition/text_formatter.h"

namespace empiric::cmd::empiricd::inner::files {

    using ::empiric::inner::layout::Kind;
    using graph::Graph;
    using graph::NodeIndex;

    Entry TreeBuilder::Dir(bool writable, std::vector<std::string> names) {
        return {static_cast<mode_t>(S_IFDIR | (writable ? 0755 : 0555)), "", std::move(names)};
    }

    Entry TreeBuilder::File(bool writable, std::string text) {
        return {static_cast<mode_t>(S_IFREG | (writable ? 0644 : 0444)), std::move(text), {}};
    }

    Entry TreeBuilder::Runnable(const tensorflow::NodeDef& node) const {
        return {
            static_cast<mode_t>(S_IFREG | 0755),
            ::empiric::inner::layout::Location::kShebang + std::string("\n") +
                text_formatter_.Node(node),
            {}
        };
    }

    std::vector<std::string> TreeBuilder::ScopeNames(
        const NodeIndex& nodes,
        const std::string& scope
    ) {
        const std::string prefix = scope.empty() ? "" : scope + "/";
        std::set<std::string> names;
        for (auto it = nodes.lower_bound(prefix);
             it != nodes.end() && it->first.starts_with(prefix);
             ++it) {
            const std::string rest = it->first.substr(prefix.size());
            const size_t slash = rest.find('/');
            names.insert(
                slash == std::string::npos ? ::empiric::inner::layout::Location::NodeFile(rest)
                                           : rest.substr(0, slash)
            );
        }

        return {names.begin(), names.end()};
    }

    std::optional<Entry> TreeBuilder::Resource(
        const Graph& graph,
        const std::string& name,
        bool list
    ) {
        if (Graph::IsScope(graph.declarations, name)) {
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

    std::optional<std::string> TreeBuilder::LibraryPath(const std::string& name) const {
        for (const OpLibrary& library : info_.op_libraries) {
            if (library.name == name) {
                return library.path;
            }
        }

        return std::nullopt;
    }

    std::optional<Entry> TreeBuilder::Untimed(
        const Graph& graph,
        const ::empiric::inner::layout::Location& location,
        bool list
    ) const {
        switch (location.kind) {
            case Kind::kRoot:
                return Dir(
                    false,
                    {::empiric::inner::layout::Location::kInfo, "library", "nodes", "resources"}
                );
            case Kind::kInfo:
                return Dir(
                    false,
                    {::empiric::inner::layout::Location::kSnapshot,
                     "logdir",
                     ::empiric::inner::layout::Location::kOpsDir,
                     "server"}
                );
            case Kind::kSnapshot:
                return File(false, binary_formatter_.Graph(graph.def));
            case Kind::kServer:
                return File(false, info_.server + "\n");
            case Kind::kLogdir:
                return File(false, info_.logdir + "\n");
            case Kind::kOps:
                return Dir(false, ops_.Libraries());
            case Kind::kOpLibrary: {
                if (!ops_.Has(location.library)) {
                    return std::nullopt;
                }
                std::vector<std::string> names;
                if (list) {
                    names = ops_.Ops(location.library);
                    if (LibraryPath(location.library)) {
                        names.emplace_back(::empiric::inner::layout::Location::kLibraryPath);
                    }
                }

                return Dir(false, std::move(names));
            }
            case Kind::kOpLibraryPath: {
                const std::optional<std::string> path = LibraryPath(location.library);

                return path ? std::optional(File(false, *path + "\n")) : std::nullopt;
            }
            case Kind::kOp: {
                std::optional<std::string> text = ops_.Text(location.library, location.name);

                return text ? std::optional(File(false, std::move(*text))) : std::nullopt;
            }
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
                if (!graph.functions.contains(location.function)) {
                    return std::nullopt;
                }

                return Dir(true, {::empiric::inner::layout::Location::kFunctionFile, "nodes"});
            case Kind::kFunction: {
                const auto it = graph.functions.find(location.function);
                if (it == graph.functions.end()) {
                    return std::nullopt;
                }
                // Without its body, which is in library/<f>/nodes/.
                tensorflow::FunctionDef def = *it->second.def;
                def.clear_node_def();

                return File(true, text_formatter_.Message(def));
            }
            case Kind::kFunctionDraft:
                return std::nullopt; // not of the graph: of DraftStore
            case Kind::kResources:
                return Resource(graph, location.name, list);
            case Kind::kScope:
            case Kind::kNode:
                break;
        }

        const NodeIndex* nodes = &graph.nodes;
        if (!location.function.empty()) {
            const auto it = graph.functions.find(location.function);
            if (it == graph.functions.end()) {
                return std::nullopt;
            }
            nodes = &it->second.nodes;
        }
        if (location.kind == Kind::kNode) {
            const auto it = nodes->find(location.name);
            if (it == nodes->end()) {
                return std::nullopt;
            }
            // A node of a function is not run alone.
            Entry entry = location.function.empty() ? Runnable(*it->second)
                                                    : File(true, text_formatter_.Node(*it->second));
            entry.time = graph.times.Find(location.name, location.function).value_or(graph.loaded);

            return entry;
        }
        if (!Graph::IsScope(*nodes, location.name)) {
            return std::nullopt;
        }
        const std::vector<std::string> names = list ? ScopeNames(*nodes, location.name)
                                                    : std::vector<std::string>{};

        return Dir(true, names);
    }

    std::optional<Entry> TreeBuilder::Build(
        const Graph& graph,
        const std::string& path,
        bool list
    ) const {
        const std::optional<::empiric::inner::layout::Location> location =
            ::empiric::inner::layout::Location::Parse(path);
        if (!location) {
            return std::nullopt;
        }
        std::optional<Entry> entry = Untimed(graph, *location, list);
        if (!entry || location->kind == Kind::kNode) {
            return entry;
        }
        const bool of_graph = location->kind == Kind::kRoot || location->kind == Kind::kSnapshot ||
            location->kind == Kind::kScope || location->kind == Kind::kLibrary ||
            location->kind == Kind::kFunctionDir || location->kind == Kind::kFunction;
        entry->time = of_graph ? graph.changed : graph.loaded;

        return entry;
    }

}
