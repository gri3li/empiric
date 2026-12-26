#include "cmd/empiric/handlers/node/inner/part_extractor.h"

#include <deque>
#include <map>

#include "inner/definition/area.h"
#include "tensorflow/core/framework/function.h"
#include "tensorflow/core/framework/op.h"

namespace empiric::cmd::empiric::handlers::node {

    tensorflow::GraphDef PartExtractor::Extract(
        const tensorflow::GraphDef& def,
        const std::set<std::string>& starts
    ) const {
        std::map<std::string, const tensorflow::NodeDef*> nodes;
        for (const tensorflow::NodeDef& node : def.node()) {
            nodes[node.name()] = &node;
        }
        const ::empiric::inner::definition::Area area{.nodes = nullptr}; // of the graph
        std::set<std::string> needed = starts;
        std::deque<std::string> queue(starts.begin(), starts.end());
        while (!queue.empty()) {
            const auto it = nodes.find(queue.front());
            queue.pop_front();
            if (it == nodes.end()) {
                continue;
            }
            for (const std::string& name : area.Referred(*it->second)) {
                if (needed.insert(name).second) {
                    queue.push_back(name);
                }
            }
        }
        tensorflow::GraphDef part;
        *part.mutable_versions() = def.versions();
        for (const tensorflow::NodeDef& node : def.node()) {
            if (needed.contains(node.name())) {
                *part.add_node() = node;
            }
        }
        if (def.has_library()) {
            AddFunctions(def, part);
        }

        return part;
    }

    void PartExtractor::AddFunctions(const tensorflow::GraphDef& def, tensorflow::GraphDef& part) {
        const tensorflow::FunctionLibraryDefinition reachable =
            tensorflow::FunctionLibraryDefinition(tensorflow::OpRegistry::Global(), def.library())
                .ReachableDefinitions(part);
        for (const tensorflow::FunctionDef& function : def.library().function()) {
            if (reachable.Contains(function.signature().name())) {
                *part.mutable_library()->add_function() = function;
            }
        }
        for (const tensorflow::GradientDef& gradient : def.library().gradient()) {
            if (reachable.Contains(gradient.function_name())) {
                *part.mutable_library()->add_gradient() = gradient;
            }
        }
    }

}
