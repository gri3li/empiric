// A loop of control flow v1 in a scope of
// the graph, as tf.while_loop makes it, made into a While node with a function
// for its body and one for its condition (definition::Functionalize):
//
//   nodes/loop/Enter.pbtxt, Merge, Switch, ..., Exit   ->   nodes/loop.pbtxt, op: "While"
//                                                           library/Loop/nodes/...
//                                                           library/Loop_cond/nodes/...
//
// TensorFlow names what it makes for itself; here the body is the function
// asked for, the condition the one of --cond, and the functions of what is in
// the loop, an If of a tf.cond or a While of a loop in it, are named after the
// body: Loop_if_then_branch_0. The nodes of a body lose the scope, loop/mul
// becomes mul; the arguments of the body and of the condition, arg0, ...,
// take the names of the inputs of the While, the outputs of the body the same,
// and the output of the condition is cond.
// The While takes the name of the call, the scope by default. The nodes the
// loop leaves are as they were, but for the inputs that now take the While.

#pragma once

#include <string>

#include "cmd/empiric/components/function_extraction.h"
#include "cmd/empiric/components/function_scope_extractor.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric {

class FunctionLoopExtractor {
public:
    // `names` must outlive the extractor.
    explicit FunctionLoopExtractor(const FunctionScopeExtractor& names)
        : names_(names) {}

    // The loop of `scope` of `def` made into a While named `call`, with the body
    // `function` and the condition `cond`. Throws std::runtime_error with why it
    // cannot be: no loop in the scope, more than one, a name taken.
    FunctionExtraction Extract(
        const tensorflow::GraphDef& def,
        const std::string& scope,
        const std::string& function,
        const std::string& cond,
        const std::string& call
    ) const;

private:
    const FunctionScopeExtractor& names_;
};

} // namespace empiric
