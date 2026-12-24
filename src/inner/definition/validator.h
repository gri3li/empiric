// The rules of the structure of a graph, which its editors keep. Whether
// TensorFlow accepts the graph is for Checked. Each Check throws EditError.
//
// A node outside tmp/ never takes a temporary one (layout::Location::
// IsTemporary()): it would name no node once the graph is saved without them.

#pragma once

#include <functional>
#include <string>

#include "inner/definition/area.h"
#include "inner/definition/edit_error.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::inner::definition {

    class Validator {
      public:
        // Checks a whole graph as NodeEditor::Put() checks a node: good names, each
        // once, inputs of nodes that exist, and functions of attributes that exist,
        // in the nodes of the graph and of the bodies.
        void Check(const tensorflow::GraphDef& def) const;

        // Whether `name` may name a node in TensorFlow:
        // [A-Za-z0-9.][A-Za-z0-9_.\-/>]*, with no empty scope.
        bool IsValidName(const std::string& name) const;

        // Whether `name` may name a function here: [A-Za-z0-9_][A-Za-z0-9_.\-]*.
        // No slash, as a function is one directory of library/, and no dot first,
        // as a hidden name there is not of a function.
        bool IsValidFunctionName(const std::string& name) const;

        void CheckName(const std::string& name) const;
        void CheckFunctionName(const std::string& name) const;

        // Each function an attribute of `node` names, such as the f of a
        // MapDataset, is of the library of `def` or an op of TensorFlow, which
        // checks such an attribute only in a run: kInvalid otherwise. Its
        // signature, which only a run of a dataset checks, is not checked.
        void CheckCalled(const tensorflow::GraphDef& def, const tensorflow::NodeDef& node) const;

        // A node of the graph out of tmp/ does not take a temporary one: `fault` is
        // kInvalid for a node written, kInUse for a move, where a node out of tmp/
        // takes the one moved in. A body has no tmp/.
        void CheckTemporary(
            const Area& area,
            const tensorflow::NodeDef& node,
            Fault fault = Fault::kInvalid
        ) const;

        // The names of functions in an attribute: `func`, and those of a list.
        static void Functions(
            const tensorflow::AttrValue& value,
            const std::function<void(const std::string&)>& f
        );
    };

}
