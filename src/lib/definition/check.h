// The check of a definition by TensorFlow: a TF_Graph made from a GraphDef, which
// checks every node by the registry of operations and infers the shapes. No
// session: empiricd does not run graphs. The GraphDef stays the truth; a checked
// graph follows it.

#pragma once

#include <string>
#include <vector>

#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::definition {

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
    TF_Graph* graph_;
};

// Whether `name` is an op of the registry of TensorFlow, which a function
// cannot be named as.
bool IsOp(const std::string& name);

// Checks the function `name` of the library of `def` by a call of it in a
// scratch graph, with a placeholder for each argument: TensorFlow checks the
// body of a function only where a node calls it, so a function no node calls
// would pass Checked(def) whatever its body. A function whose arguments take
// their types from its attributes, or are resources or variants, is checked
// by its calls only: a placeholder of the right type cannot be made for it.
// Throws tf::Error.
void CheckFunction(const tensorflow::GraphDef& def, const std::string& name);

// `node` put into `def`, as empiricd puts a written node: the structure of
// the graph (inner::definition::NodeEditor::Put()), then TensorFlow, which checks a new node alone and
// a node in place of another with the whole graph. Returns the node as
// TensorFlow completes it, with its default and inferred attributes, so a
// client tells why a node is refused before it writes the file. Throws
// inner::definition::EditError or tf::Error; `def` stays as it is.
//
// With `function`, a node of its body, as empiricd puts one: the whole graph
// checked, and the function by CheckFunction(). Returned as it is: TensorFlow
// keeps a body as written.
tensorflow::NodeDef CheckPut(
    const tensorflow::GraphDef& def,
    const tensorflow::NodeDef& node,
    const std::string& function = ""
);

} // namespace empiric::definition
