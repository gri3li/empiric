// The placeholders a run needs a value for.

#pragma once

#include <set>
#include <string>
#include <vector>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::node {

class FeedBuilder {
public:
    // Those of a run of `starts`, in the order of the graph. It goes through the
    // inputs, control inputs too, as a run does; a node in `fed` has its value
    // given, and what is above it is not gone through. A PlaceholderWithDefault
    // needs none.
    std::vector<const tensorflow::NodeDef*> Build(
        const tensorflow::GraphDef& def,
        const std::vector<std::string>& starts,
        const std::set<std::string>& fed
    ) const;
};

} // namespace empiric::cmd::empiric::handlers::node
