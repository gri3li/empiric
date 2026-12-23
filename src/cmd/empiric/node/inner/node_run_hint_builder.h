// What to do about an error of a run, for the errors a user meets first: for a
// placeholder with no value, an --input of each placeholder the run needs and
// is not given, as empiric node show --feeds finds them, "hint: --input
// x=<float> --input k=<int32 [3]>"; for a variable with no value, the node that
// sets it.

#pragma once

#include <set>
#include <string>
#include <vector>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric {

class NodeRunHintBuilder {
public:
    // The hint of `message` for a run of `starts` of `def` with `fed` given;
    // "" for an error it has none for.
    std::string Build(
        const std::string& message,
        const tensorflow::GraphDef& def,
        const std::vector<std::string>& starts,
        const std::set<std::string>& fed
    ) const;

private:
    // The value of a placeholder as --input wants it: x=<float>, with its
    // shape when it is known, x=<float [? 3]>.
    std::string InputOf(const tensorflow::NodeDef& node) const;
};

} // namespace empiric
