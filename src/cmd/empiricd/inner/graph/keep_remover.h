// The NoOps .keep that mkdir made to keep its scopes.

#pragma once

#include <string>

#include "inner/definition/node_editor.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiricd::inner::graph {

    class KeepRemover {
      public:
        // What it takes must outlive it.
        explicit KeepRemover(const ::empiric::inner::definition::NodeEditor& node_editor)
            : node_editor_(node_editor) {}

        // Removes those of the scopes above `name`, a node just written or moved
        // there, or a scope moved there: it keeps them now. A .keep removes none,
        // so mkdir -p keeps every scope it makes, and a .keep that another node
        // takes as an input stays. Whether one went.
        bool Remove(
            tensorflow::GraphDef& def,
            const std::string& name,
            const std::string& function = ""
        ) const;

      private:
        const ::empiric::inner::definition::NodeEditor& node_editor_;
    };

}
