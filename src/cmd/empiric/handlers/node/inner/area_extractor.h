// The nodes of an area as a graph of its own.

#pragma once

#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::node {

class AreaExtractor {
public:
    // Those of `def`, or of the body of the function `function` without its
    // arguments, which are no nodes. Throws std::runtime_error when there is no
    // such function.
    tensorflow::GraphDef Extract(
        const tensorflow::GraphDef& def,
        const std::string& function
    ) const;
};

} // namespace empiric::cmd::empiric::handlers::node
