#include "definition/loop.h"

#include "tensorflow/compiler/tf2xla/functionalize_control_flow.h"
#include "tensorflow/core/common_runtime/graph_constructor.h"
#include "tensorflow/core/framework/function.h"
#include "tensorflow/core/framework/op.h"
#include "tensorflow/core/graph/graph.h"
#include "tf/status.h"

namespace empiric::definition {

tensorflow::GraphDef Functionalize(const tensorflow::GraphDef& def, const std::string& scope) {
    tensorflow::FunctionLibraryDefinition library(tensorflow::OpRegistry::Global(), def.library());
    tensorflow::Graph graph(library);
    tensorflow::GraphConstructorOptions options;
    options.allow_internal_ops = true;
    absl::Status status = tensorflow::ConvertGraphDefToGraph(options, def, &graph);
    if (!status.ok()) {
        throw tf::Error("the graph: " + tf::Clean(std::string(status.message())));
    }
    const std::string prefix = scope.empty() ? "" : scope + "/";
    status =
        tensorflow::FunctionalizeControlFlow(&graph, &library, [&](const tensorflow::Node* node) {
            return node->name().starts_with(prefix);
        });
    if (!status.ok()) {
        throw tf::Error("the loop of " + scope + ": " + tf::Clean(std::string(status.message())));
    }
    tensorflow::GraphDef out;
    graph.ToGraphDef(&out);
    // Not mutable_library() of a graph with none: it would make one.
    if (library.num_functions() > 0) {
        *out.mutable_library() = library.ToProto();
    }
    return out;
}

} // namespace empiric::definition
