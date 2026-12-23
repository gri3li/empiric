// The check of the body of a function. TensorFlow checks it only where a node
// calls it, so a function no node calls would pass Checked whatever its body.

#pragma once

#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::inner::definition {

class FunctionChecker {
public:
    // Checks the function `name` of the library of `def` by a call of it in a
    // scratch graph with the library, a placeholder for each argument. A
    // function whose arguments take their types from its attributes, or are
    // resources or variants, is checked by its calls only: a placeholder of the
    // right type cannot be made for it. Throws tf::Error.
    void Check(const tensorflow::GraphDef& def, const std::string& name) const;
};

} // namespace empiric::inner::definition
