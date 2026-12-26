// The names of a graph, by which its nodes and functions are files. Whether
// what a node names is there is not asked. Each Check throws EditError.

#pragma once

#include <functional>
#include <string>

#include "inner/definition/edit_error.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::inner::definition {

    class Validator {
      public:
        // Checks the names of a whole graph: good ones of its nodes, and each once,
        // of the nodes, of the functions and of the nodes of each body.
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

        // The names of functions in an attribute: `func`, and those of a list.
        static void Functions(
            const tensorflow::AttrValue& value,
            const std::function<void(const std::string&)>& f
        );

      private:
        // Whether each of `nodes` has a name of its own; `where` ends the error.
        static void CheckOnce(
            const google::protobuf::RepeatedPtrField<tensorflow::NodeDef>& nodes,
            const std::string& where
        );
    };

}
