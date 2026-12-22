// The loops of control flow v1, the frames of Enter, Merge, Switch,
// NextIteration and Exit that tf.while_loop makes in a graph, made into While
// nodes with a function for the condition and one for the body: the pass of
// TensorFlow that XLA runs, FunctionalizeControlFlow. A tf.cond in a loop
// becomes an If with a function for each branch, a loop in a loop a While in
// the body.

#pragma once

#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::definition {

// `def` with the loops of the nodes of `scope` made into While nodes, and
// their functions in the library, with the names TensorFlow gives:
// _functionalize_body_0, _functionalize_cond_0. The nodes out of the scope are
// left as they are. The variables of a loop keep the order of its Enter
// nodes in `def`, which is the order of the loop_vars of tf.while_loop.
// Throws tf::Error with why TensorFlow cannot, such as a loop with a node out
// of the scope.
tensorflow::GraphDef Functionalize(const tensorflow::GraphDef& def, const std::string& scope);

} // namespace empiric::definition
