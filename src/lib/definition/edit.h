// The changes of a graph that keep its structure right: a node is added,
// replaced, removed or renamed, and the inputs of other nodes follow. Whether
// TensorFlow accepts the result is for the code that compiles it.

#pragma once

#include <stdexcept>
#include <string>
#include <vector>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::definition {

// Why a change was refused.
enum class Fault {
    kNotFound, // no such node or scope
    kExists, // the new name is taken
    kInUse, // other nodes take it as an input
    kInvalid, // a bad name, or an input of no node
    kNotEmpty, // a function whose body has nodes
};

struct EditError : std::runtime_error {
    EditError(Fault fault, const std::string& message)
        : std::runtime_error(message)
        , fault(fault) {}

    Fault fault;
};

// Each change changes `def` or throws EditError and leaves `def` as it was.
//
// A change of nodes is in an area, as in layout: the nodes of the graph, or
// with `function` the body of that function, kNotFound if there is none. In a
// body an input is as TensorFlow has it there: `x`, an argument of the
// function, `mul:z:0`, an output of a node by its name, or `^mul`; and the
// `ret` and `control_ret` of the function name its nodes too, as inputs do.
//
// A node of the graph out of tmp/ never takes a temporary one
// (layout::IsTemporary()): it would name no node once the graph is saved
// without them. Put and Check refuse it, kInvalid; Rename and RenameScope,
// kInUse: a node out of tmp/ takes the one that would move in.

// Adds `node`, or replaces the node of its name. Its inputs are of nodes
// that exist, or of arguments in a body, and each function an attribute
// names, such as the f of a MapDataset, is of the library or an op of
// TensorFlow: kInvalid otherwise, since TensorFlow checks it only in a run.
void Put(
    tensorflow::GraphDef& def,
    const tensorflow::NodeDef& node,
    const std::string& function = ""
);

// Removes a node that is no input of another, nor in the ret of its function.
void Remove(tensorflow::GraphDef& def, const std::string& name, const std::string& function = "");

// Renames a node, and the inputs and the colocations (`_class: "loc:@x"`) of
// the others that name it, and the ret of its function.
void Rename(
    tensorflow::GraphDef& def,
    const std::string& from,
    const std::string& to,
    const std::string& function = ""
);

// Renames a scope: every node "<from>/..." becomes "<to>/...", and the inputs
// follow, as in Rename(). The node named <from> itself, if any, stays.
void RenameScope(
    tensorflow::GraphDef& def,
    const std::string& from,
    const std::string& to,
    const std::string& function = ""
);

// The functions of the library, as wholes. A function is called by a node
// whose op is its name, or that names it in an attribute of a function, such
// as `body` of While; and by a gradient of the library.

// Adds a function `name` with no arguments, outputs or body.
void MakeFunction(tensorflow::GraphDef& def, const std::string& name);

// Puts `function` in place of the function of its name, but its body: all
// else of it, such as its signature and ret, comes from `function`, which
// has no body of its own (kInvalid). Its ret names nodes of the body or
// arguments.
void PutFunction(tensorflow::GraphDef& def, const tensorflow::FunctionDef& function);

// Removes a function that nothing calls (kInUse) and whose body is empty
// (kNotEmpty).
void RemoveFunction(tensorflow::GraphDef& def, const std::string& name);

// Renames a function, and what calls it follows.
void RenameFunction(tensorflow::GraphDef& def, const std::string& from, const std::string& to);

// What calls the function `name`: "y" for a node of the graph, "f:mul" for a
// node of the body of f, "gradient of f" for the library.
std::vector<std::string> Callers(const tensorflow::GraphDef& def, const std::string& name);

// Checks a whole graph as Put() checks a node: good names, each once, inputs
// of nodes that exist, and functions of attributes that exist, in the nodes
// of the graph and of the bodies.
void Check(const tensorflow::GraphDef& def);

// Whether `name` may name a node in TensorFlow: [A-Za-z0-9.][A-Za-z0-9_.\-/>]*,
// with no empty scope.
bool IsValidName(const std::string& name);

// Whether `name` may name a function here: [A-Za-z0-9_][A-Za-z0-9_.\-]*. No
// slash, as a function is one directory of library/, and no dot first, as
// a hidden name there is not of a function.
bool IsValidFunctionName(const std::string& name);

} // namespace empiric::definition
