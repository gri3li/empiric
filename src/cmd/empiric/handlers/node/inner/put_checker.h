// A node checked before it is written, so a client tells what is wrong with it
// where a write gives only an errno.

#pragma once

#include <string>

#include "cmd/empiric/inner/graph/edit_checker.h"
#include "cmd/empiric/inner/graph/part_extractor.h"
#include "inner/definition/completer.h"
#include "inner/definition/validator.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class PutChecker {
      public:
        // What it takes must outlive it.
        PutChecker(
            const inner::graph::EditChecker& edits,
            const inner::graph::PartExtractor& parts,
            const ::empiric::inner::definition::Completer& completer,
            const ::empiric::inner::definition::Validator& validator
        )
            : edits_(edits)
            , parts_(parts)
            , completer_(completer)
            , validator_(validator) {}

        struct Checked {
            // With its default and inferred attributes. A node of a body is as
            // given: TensorFlow keeps a body as written.
            tensorflow::NodeDef node;
            // What does not fit between it and the nodes and functions it names, or
            // those that take it, a problem a line, maybe with a hint; "" for
            // nothing. A change of another node may mend it.
            std::string broken;
        };

        // `node` put into `def`, in the body of `function` if one is given. Only
        // the node, what it needs and what takes it matter: a node that is broken
        // elsewhere does not. Throws inner::definition::EditError or tf::Error for a
        // node that is wrong in itself; `def` stays as it is.
        Checked Check(
            const tensorflow::GraphDef& def,
            const tensorflow::NodeDef& node,
            const std::string& function = ""
        ) const;

      private:
        // Has TensorFlow add `node` to what it needs of `def`, which completes it.
        // Returns why it does not, "" when it does, or when what the node needs is
        // broken itself, so that TensorFlow cannot tell.
        std::string Add(const tensorflow::GraphDef& def, tensorflow::NodeDef& node) const;

        // Completes `node` of the graph `def`, which has it, as far as can be told.
        tensorflow::NodeDef Complete(
            const tensorflow::GraphDef& def,
            const tensorflow::NodeDef& node
        ) const;

        static void Put(
            tensorflow::GraphDef& def,
            const tensorflow::NodeDef& node,
            const std::string& function
        );

        const inner::graph::EditChecker& edits_;
        const inner::graph::PartExtractor& parts_;
        const ::empiric::inner::definition::Completer& completer_;
        const ::empiric::inner::definition::Validator& validator_;
    };

}
