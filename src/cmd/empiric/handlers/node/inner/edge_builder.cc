#include "cmd/empiric/handlers/node/inner/edge_builder.h"

#include <set>

#include "inner/definition/input.h"

namespace empiric::cmd::empiric::handlers::node {

    std::map<std::string, std::vector<EdgeBuilder::Edge>> EdgeBuilder::Build(
        const tensorflow::GraphDef& def,
        bool consumers
    ) const {
        std::map<std::string, std::vector<Edge>> edges;
        for (const tensorflow::NodeDef& node : def.node()) {
            edges[node.name()];
        }
        for (const tensorflow::NodeDef& node : def.node()) {
            std::set<std::string> seen;
            for (const std::string& input : node.input()) {
                const bool control = input.starts_with('^');
                const std::string from = ::empiric::inner::definition::Input::Node(
                    control ? input.substr(1) : input
                );
                edges[from]; // it may be no node: then nothing is above it
                if (!consumers) {
                    std::string after = control ? "" : input.substr(from.size());
                    if (after == ":0") {
                        after.clear();
                    }
                    edges[node.name()].push_back({from, control ? "^" : "", after});
                } else if (seen.insert(from).second) {
                    edges[from].push_back({node.name(), "", ""});
                }
            }
        }

        return edges;
    }

}
