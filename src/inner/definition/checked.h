// The check of a definition by TensorFlow: a TF_Graph made from a GraphDef,
// which checks every node by the registry of operations and infers the shapes.
// No session: empiricd does not run graphs. The GraphDef stays the truth; a
// checked graph follows it. A TF_Graph only grows: to remove or change a node,
// make a new Checked of the changed GraphDef.

#pragma once

#include <map>
#include <memory>
#include <string>
#include <vector>

#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::inner::definition {

    class Checked {
      public:
        // Imports `def` into a new TF_Graph, which checks every node. Throws
        // tf::Error.
        explicit Checked(const tensorflow::GraphDef& def);
        ~Checked();
        Checked(const Checked&) = delete;
        Checked& operator=(const Checked&) = delete;

        // Adds `node` to the graph with TF_NewOperation: TensorFlow checks it by
        // the registry of operations, infers its shapes and fills the default
        // attributes. Returns the node as TensorFlow keeps it. Throws tf::Error and
        // leaves the graph as it was, unless Has() says the node got in.
        tensorflow::NodeDef Extend(const tensorflow::NodeDef& node);

        // `node` as Extend() would give it, but without adding it: TensorFlow
        // checks it and fills its attributes in a scratch graph, where each input
        // is a placeholder of the type and the shape of that output here. For a
        // node that replaces another, which Extend() cannot do. Throws tf::Error.
        tensorflow::NodeDef Complete(const tensorflow::NodeDef& node) const;

        // Whether the graph has the node `name`. After Extend() failed, it tells
        // whether the node got in anyway, and the graph must be made anew.
        bool Has(const std::string& name) const;

        // The node `name` as TensorFlow keeps it. Throws tf::Error.
        tensorflow::NodeDef Canonical(const std::string& name) const;

        // The types of the inputs and of the outputs of the node `name`, as
        // TensorFlow infers them: a reference is a type over 100, float_ref is
        // DT_FLOAT_REF. None for a node it has not.
        std::vector<tensorflow::DataType> InputTypes(const std::string& name) const;
        std::vector<tensorflow::DataType> OutputTypes(const std::string& name) const;

      private:
        using Buffer = std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)>;

        // The operations of the graph for those of a scratch graph that stand in
        // for them, as Complete() makes: a placeholder for each input.
        using Real = std::map<TF_Operation*, TF_Operation*>;

        static Buffer NewBuffer();

        // The output of `input`, "x" or "x:1"; throws when there is no node x or
        // the number is not one.
        static TF_Output Output(
            TF_Graph* graph,
            const std::string& node_name,
            const std::string& input
        );

        // How many of the inputs of `node` each argument of `def` takes: 1, the
        // size of a list by its attribute, or the rest of the inputs for the one
        // list without its attribute, as in AddN(x, y, z); two such are refused.
        static std::vector<int> ArgumentSizes(
            const tensorflow::OpDef& def,
            const tensorflow::NodeDef& node,
            int inputs
        );

        static tensorflow::NodeDef CanonicalOf(TF_Graph* graph, const std::string& name);

        static TF_Operation* RealOf(const Real& real, TF_Operation* op);

        // The name of a type as a user writes it: float, int32.
        static std::string TypeName(TF_DataType type);

        // What to do about the input `op` of the wrong type, `want`: a node with a
        // dtype of its own, such as a Const or a Placeholder, takes another; the
        // output of another op needs a Cast.
        static std::string TypeHint(TF_Operation* op, TF_DataType want);

        // Checks that the inputs of `node` agree on the types of `def`, before
        // TensorFlow does, which names the whole OpDef: a type of an argument, an
        // attribute given, or else the first input of an attribute, sets it.
        static void CheckTypes(
            const tensorflow::OpDef& def,
            const tensorflow::NodeDef& node,
            const std::vector<std::vector<TF_Output>>& arguments,
            const Real& real
        );

        // Adds `node` to `graph` with TF_NewOperation and returns it as TensorFlow
        // keeps it. An attribute the op does not have is refused, but the internal
        // ones, such as _class. Throws tf::Error.
        static tensorflow::NodeDef Add(
            TF_Graph* graph,
            const tensorflow::NodeDef& node,
            const Real& real = {}
        );

        TF_Graph* graph_;
    };

}
