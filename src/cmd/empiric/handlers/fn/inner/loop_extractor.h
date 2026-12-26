// A loop of control flow v1 in a scope of
// the graph, as tf.while_loop makes it, made into a While node with a function
// for its body and one for its condition (Functionalizer):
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

#include "cmd/empiric/handlers/fn/inner/extraction.h"
#include "cmd/empiric/handlers/fn/inner/functionalizer.h"
#include "cmd/empiric/handlers/fn/inner/scope_extractor.h"
#include "cmd/empiric/inner/graph/part_extractor.h"
#include "inner/definition/completer.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/validator.h"
#include "inner/op/registry.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

    class LoopExtractor {
      public:
        // What it takes must outlive it.
        LoopExtractor(
            const ScopeExtractor& names,
            const ::empiric::inner::definition::Validator& validator,
            const ::empiric::inner::definition::FunctionEditor& function_editor,
            const ::empiric::inner::op::Registry& registry,
            const Functionalizer& functionalizer,
            const inner::graph::PartExtractor& parts,
            const ::empiric::inner::definition::Completer& completer
        )
            : names_(names)
            , validator_(validator)
            , function_editor_(function_editor)
            , registry_(registry)
            , functionalizer_(functionalizer)
            , parts_(parts)
            , completer_(completer) {}

        // The loop of `scope` of `def` made into a While named `call`, with the body
        // `function` and the condition `cond`. Throws std::runtime_error with why it
        // cannot be: no loop in the scope, more than one, a name taken. TensorFlow
        // has to accept the loop, what takes it, and what these need; the rest may be
        // broken.
        Extraction Extract(
            const tensorflow::GraphDef& def,
            const std::string& scope,
            const std::string& function,
            const std::string& cond,
            const std::string& call
        ) const;

      private:
        // The part of `def` that has the nodes of `scope` and those that take them.
        tensorflow::GraphDef Part(const tensorflow::GraphDef& def, const std::string& scope) const;

        // `input` of a node of the graph or of a body, ^n, n, n:1 or n:z:0, with its
        // node renamed by `rename`, a node it has not left as it is.
        static std::string Renamed(
            const std::string& input,
            const std::map<std::string, std::string>& rename
        );

        // Renames the nodes and the arguments of the body of `function` by `rename`,
        // and its outputs by `outputs`: their names, the inputs that name them and
        // the ret.
        static void RenameIn(
            tensorflow::FunctionDef& function,
            const std::map<std::string, std::string>& rename,
            const std::map<std::string, std::string>& outputs
        );

        const ScopeExtractor& names_;
        const ::empiric::inner::definition::Validator& validator_;
        const ::empiric::inner::definition::FunctionEditor& function_editor_;
        const ::empiric::inner::op::Registry& registry_;
        const Functionalizer& functionalizer_;
        const inner::graph::PartExtractor& parts_;
        const ::empiric::inner::definition::Completer& completer_;
    };

}
