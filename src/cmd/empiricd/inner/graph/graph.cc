#include "cmd/empiricd/inner/graph/graph.h"

#include <optional>

#include "inner/definition/resource.h"

namespace empiric::cmd::empiricd::inner::graph {

    bool Graph::IsScope(const NodeIndex& nodes, const std::string& name) {
        if (name.empty()) {
            return true;
        }
        const std::string prefix = name + "/";
        const auto it = nodes.lower_bound(prefix);

        return it != nodes.end() && it->first.starts_with(prefix);
    }

    void Graph::Reindex() {
        nodes.clear();
        for (const tensorflow::NodeDef& node : def.node()) {
            nodes[node.name()] = &node;
        }
        functions.clear();
        for (const tensorflow::FunctionDef& function : def.library().function()) {
            FunctionIndex& index = functions[function.signature().name()];
            index.def = &function;
            for (const tensorflow::NodeDef& node : function.node_def()) {
                index.nodes[node.name()] = &node;
            }
        }
        // The first node wins when two declare one resource.
        declarations.clear();
        for (const tensorflow::NodeDef& node : def.node()) {
            const std::optional<std::string> name = ::empiric::inner::definition::Resource::Name(
                node
            );
            if (name) {
                declarations.emplace(*name, &node);
            }
        }
    }

}
