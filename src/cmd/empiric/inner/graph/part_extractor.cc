#include "cmd/empiric/inner/graph/part_extractor.h"

#include <deque>
#include <map>

#include "inner/definition/area.h"
#include "tensorflow/core/framework/function.h"
#include "tensorflow/core/framework/op.h"

namespace empiric::cmd::empiric::inner::graph {

    tensorflow::GraphDef PartExtractor::Extract(
        const tensorflow::GraphDef& def,
        const std::set<std::string>& starts
    ) const {
        return Extract(def, starts, {});
    }

    tensorflow::GraphDef PartExtractor::Extract(
        const tensorflow::GraphDef& def,
        const std::set<std::string>& starts,
        const tensorflow::GraphDef& callers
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
            tensorflow::GraphDef calling = callers;
            calling.mutable_node()->MergeFrom(part.node());
            AddFunctions(def, calling, part);
        }

        return part;
    }

    tensorflow::GraphDef PartExtractor::ExtractFunction(
        const tensorflow::GraphDef& def,
        const std::string& name
    ) const {
        // As a node that calls it.
        tensorflow::GraphDef caller;
        caller.add_node()->set_op(name);
        tensorflow::GraphDef part;
        *part.mutable_versions() = def.versions();
        AddFunctions(def, caller, part);

        return part;
    }

    void PartExtractor::AddFunctions(
        const tensorflow::GraphDef& def,
        const tensorflow::GraphDef& callers,
        tensorflow::GraphDef& part
    ) {
        const tensorflow::FunctionLibraryDefinition reachable =
            tensorflow::FunctionLibraryDefinition(tensorflow::OpRegistry::Global(), def.library())
                .ReachableDefinitions(callers);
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
