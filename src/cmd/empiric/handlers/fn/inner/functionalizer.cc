#include "cmd/empiric/handlers/fn/inner/functionalizer.h"

#include <cstdio>
#include <map>
#include <set>

#include "inner/tf/status.h"
#include "tensorflow/compiler/tf2xla/functionalize_control_flow.h"
#include "tensorflow/core/common_runtime/graph_constructor.h"
#include "tensorflow/core/framework/function.h"
#include "tensorflow/core/framework/op.h"
#include "tensorflow/core/graph/graph.h"

namespace empiric::cmd::empiric::handlers::fn {

    tensorflow::GraphDef Functionalizer::Functionalize(
        const tensorflow::GraphDef& def,
        const std::string& scope
    ) const {
        tensorflow::FunctionLibraryDefinition library(
            tensorflow::OpRegistry::Global(),
            def.library()
        );
        tensorflow::Graph graph(library);
        tensorflow::GraphConstructorOptions options;
        options.allow_internal_ops = true;
        const std::string prefix = scope.empty() ? "" : scope + "/";
        absl::Status status = tensorflow::ConvertGraphDefToGraph(
            options,
            EntersInOrder(def, prefix),
            &graph
        );
        if (!status.ok()) {
            throw ::empiric::inner::tf::Error(
                "the graph: " + ::empiric::inner::tf::Status::Clean(std::string(status.message()))
            );
        }
        status = tensorflow::FunctionalizeControlFlow(
            &graph,
            &library,
            [&](const tensorflow::Node* node) { return node->name().starts_with(prefix); }
        );
        if (!status.ok()) {
            throw ::empiric::inner::tf::Error(
                "the loop of " + scope + ": " +
                ::empiric::inner::tf::Status::Clean(std::string(status.message()))
            );
        }
        tensorflow::GraphDef out;
        graph.ToGraphDef(&out);
        // Not mutable_library() of a graph with none: it would make one.
        if (library.num_functions() > 0) {
            *out.mutable_library() = library.ToProto();
        }

        return out;
    }

    tensorflow::GraphDef Functionalizer::EntersInOrder(
        const tensorflow::GraphDef& def,
        const std::string& prefix
    ) {
        std::set<std::string> names;
        for (const tensorflow::NodeDef& node : def.node()) {
            names.insert(node.name());
        }
        std::map<std::string, std::string> rename;
        for (const tensorflow::NodeDef& node : def.node()) {
            if ((node.op() != "Enter" && node.op() != "RefEnter") ||
                !node.name().starts_with(prefix)) {
                continue;
            }
            std::string name;
            for (int extra = 0; name.empty() || names.contains(name); ++extra) {
                char number[16];
                std::snprintf(number, sizeof number, "%06zu", rename.size());
                name = prefix + ".enter." + number + std::string(static_cast<size_t>(extra), '_');
            }
            names.insert(name);
            rename[node.name()] = name;
        }
        tensorflow::GraphDef renamed = def;
        for (tensorflow::NodeDef& node : *renamed.mutable_node()) {
            if (const auto it = rename.find(node.name()); it != rename.end()) {
                node.set_name(it->second);
            }
            for (std::string& input : *node.mutable_input()) {
                const bool control = input.starts_with('^');
                const std::string core = control ? input.substr(1) : input;
                const size_t colon = core.find(':');
                const auto it = rename.find(core.substr(0, colon));
                if (it != rename.end()) {
                    input = (control ? "^" : "") + it->second +
                        (colon == std::string::npos ? "" : core.substr(colon));
                }
            }
        }

        return renamed;
    }

}
