// A NodeDef changed as the commands that write a node file change it, before it
// is checked.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/inner/attr/body_builder.h"
#include "cmd/empiric/inner/client/node_file.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class Editor {
      public:
        // `bodies` must outlive it.
        explicit Editor(const inner::attr::BodyBuilder& bodies)
            : bodies_(bodies) {}

        // Gives `node` the comment of `lines`, a line each, as --comment gives
        // them; at least one.
        void SetComment(tensorflow::NodeDef& node, const std::vector<std::string>& lines) const;

        // The inputs of a node of a body as TensorFlow has them there: mul and
        // mul:1 as mul:z:0 (inner::attr::BodyBuilder::Input()). Those of the graph stay.
        void ResolveBodyInputs(
            tensorflow::NodeDef& node,
            const inner::client::NodeFile& located,
            const tensorflow::GraphDef& graph
        ) const;

      private:
        const inner::attr::BodyBuilder& bodies_;
    };

}
