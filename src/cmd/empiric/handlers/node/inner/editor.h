// A NodeDef changed as the commands that write a node file change it, before it
// is checked.

#pragma once

#include <string>
#include <vector>

#include "client/client.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::cmd::empiric::handlers::node {

class Editor {
public:
    // Gives `node` the comment of `lines`, a line each, as --comment gives
    // them; at least one.
    void SetComment(tensorflow::NodeDef& node, const std::vector<std::string>& lines) const;

    // The inputs of a node of a body as TensorFlow has them there: mul and
    // mul:1 as mul:z:0 (attr::BodyInput()). Those of the graph stay.
    void ResolveBodyInputs(
        tensorflow::NodeDef& node,
        const client::NodeFile& located,
        const tensorflow::GraphDef& graph
    ) const;
};

} // namespace empiric::cmd::empiric::handlers::node
