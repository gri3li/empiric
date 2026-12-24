// A node checked before it is written, as empiricd checks a written one, so a
// client tells why it is refused before it writes the file.

#pragma once

#include <string>

#include "inner/definition/function_checker.h"
#include "inner/definition/node_editor.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class PutChecker {
      public:
        // What it takes must outlive it.
        PutChecker(
            const ::empiric::inner::definition::NodeEditor& node_editor,
            const ::empiric::inner::definition::FunctionChecker& function_checker
        )
            : node_editor_(node_editor)
            , function_checker_(function_checker) {}

        // `node` put into `def`: the structure of the graph (NodeEditor::Put()),
        // then TensorFlow, which checks a new node alone and a node in place of
        // another with the whole graph. Returns the node as TensorFlow completes
        // it, with its default and inferred attributes. Throws
        // inner::definition::EditError or tf::Error; `def` stays as it is.
        //
        // With `function`, a node of its body: the whole graph is checked, and the
        // function by a call of its own. Returned as it is: TensorFlow keeps a body
        // as written.
        tensorflow::NodeDef Check(
            const tensorflow::GraphDef& def,
            const tensorflow::NodeDef& node,
            const std::string& function = ""
        ) const;

      private:
        const ::empiric::inner::definition::NodeEditor& node_editor_;
        const ::empiric::inner::definition::FunctionChecker& function_checker_;
    };

}
