// The NoOps .keep that mkdir made to keep its scopes.

#pragma once

#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiricd::inner::graph {

class KeepRemover {
public:
    // Removes those of the scopes above `name`, a node just written or moved
    // there, or a scope moved there: it keeps them now. A .keep removes none,
    // so mkdir -p keeps every scope it makes, and a .keep that another node
    // takes as an input stays. Whether one went.
    bool Remove(
        tensorflow::GraphDef& def,
        const std::string& name,
        const std::string& function = ""
    ) const;
};

} // namespace empiric::cmd::empiricd::inner::graph
