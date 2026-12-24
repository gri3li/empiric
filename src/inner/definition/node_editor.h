// The changes of the nodes of a graph that keep its structure right: a node is
// added, replaced, removed or renamed, and the inputs of other nodes follow.
// Each change changes `def` or throws EditError and leaves `def` as it was. A
// change is in an area (Area): the nodes of the graph, or with `function` the
// body of that function, kNotFound if there is none. A node out of tmp/ never
// takes a temporary one (Validator): Put refuses it, kInvalid; Rename and
// RenameScope, kInUse.

#pragma once

#include <string>

#include "inner/definition/validator.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::inner::definition {

    class NodeEditor {
      public:
        // `validator` must outlive the editor.
        explicit NodeEditor(const Validator& validator)
            : validator_(validator) {}

        // Adds `node`, or replaces the node of its name. Its inputs are of nodes
        // that exist, or of arguments in a body, and the functions its attributes
        // name exist (Validator::CheckCalled()).
        void Put(
            tensorflow::GraphDef& def,
            const tensorflow::NodeDef& node,
            const std::string& function = ""
        ) const;

        // Removes a node that is no input of another, nor in the ret of its
        // function.
        void Remove(
            tensorflow::GraphDef& def,
            const std::string& name,
            const std::string& function = ""
        ) const;

        // Renames a node, and the inputs and the colocations (`_class: "loc:@x"`)
        // of the others that name it, and the ret of its function.
        void Rename(
            tensorflow::GraphDef& def,
            const std::string& from,
            const std::string& to,
            const std::string& function = ""
        ) const;

        // Renames a scope: every node "<from>/..." becomes "<to>/...", and the
        // inputs follow, as in Rename(). The node named <from> itself, if any,
        // stays.
        void RenameScope(
            tensorflow::GraphDef& def,
            const std::string& from,
            const std::string& to,
            const std::string& function = ""
        ) const;

      private:
        const Validator& validator_;
    };

}
