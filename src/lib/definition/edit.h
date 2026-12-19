// The changes of a graph that keep its structure right: a node is added,
// replaced, removed or renamed, and the inputs of other nodes follow. Whether
// TensorFlow accepts the result is for the code that compiles it.

#pragma once

#include <stdexcept>
#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::definition {

// Why a change was refused.
enum class Fault {
    kNotFound, // no such node or scope
    kExists, // the new name is taken
    kInUse, // other nodes take it as an input
    kInvalid, // a bad name, or an input of no node
};

struct EditError : std::runtime_error {
    EditError(Fault fault, const std::string& message)
        : std::runtime_error(message)
        , fault(fault) {}

    Fault fault;
};

// Each change is of the nodes of the graph, not of the bodies of functions. It
// changes `def` or throws EditError and leaves `def` as it was. A node out of
// tmp/ never takes a temporary one (layout::IsTemporary()): it would name no
// node once the graph is saved without them. Put and Check refuse it,
// kInvalid; Rename and RenameScope, kInUse: a node out of tmp/ takes the one
// that would move in.

// Adds `node`, or replaces the node of its name. Its inputs are of nodes
// that exist.
void Put(tensorflow::GraphDef& def, const tensorflow::NodeDef& node);

// Removes a node that is no input of another.
void Remove(tensorflow::GraphDef& def, const std::string& name);

// Renames a node, and the inputs and the colocations (`_class: "loc:@x"`) of
// the others that name it.
void Rename(tensorflow::GraphDef& def, const std::string& from, const std::string& to);

// Renames a scope: every node "<from>/..." becomes "<to>/...", and the inputs
// follow, as in Rename(). The node named <from> itself, if any, stays.
void RenameScope(tensorflow::GraphDef& def, const std::string& from, const std::string& to);

// Checks a whole graph as Put() checks a node: good names, each once, and
// inputs of nodes that exist.
void Check(const tensorflow::GraphDef& def);

// Whether `name` may name a node in TensorFlow: [A-Za-z0-9.][A-Za-z0-9_.\-/>]*,
// with no empty scope.
bool IsValidName(const std::string& name);

} // namespace empiric::definition
