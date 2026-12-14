// The schema, what to compute: a graph of TensorFlow as its GraphDef, with
// indexes of its nodes and functions by name, and the syntax of the inputs of a
// node.

#pragma once

#include <map>
#include <optional>
#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace tfvfs::schema {

// Nodes by name, with the scopes: "dense/MatMul". Sorted, so the nodes of a
// scope are next to each other.
using NodeIndex = std::map<std::string, const tensorflow::NodeDef*>;

struct FunctionIndex {
    const tensorflow::FunctionDef* def;
    NodeIndex nodes; // of its body
};

// The GraphDef and its indexes, which point into it: a change of `def` is
// followed by Reindex(). Not copied or moved, so the indexes stay right.
struct Graph {
    Graph() = default;
    Graph(const Graph&) = delete;
    Graph& operator=(const Graph&) = delete;
    ~Graph() = default;

    tensorflow::GraphDef def;
    NodeIndex nodes;
    std::map<std::string, FunctionIndex> functions; // by the name of the signature
    // The resources of the data that the graph declares, by the name of the
    // resource (ResourceName()), each with the node that declares it.
    NodeIndex resources;
};

// Reads the GraphDef in `path` into graph.def, then calls Reindex(): text if
// the name ends in .pbtxt, binary otherwise. Throws std::runtime_error with the
// message of TensorFlow, which names the file.
void Load(Graph& graph, const std::string& path);

// Makes the indexes of graph.def anew.
void Reindex(Graph& graph);

// Writes `def` to `path` as Load() reads it: text if the name ends in .pbtxt,
// binary otherwise. Atomic: it writes a temporary file next to `path`, then
// renames it, so `path` has the old graph or the new one. Throws
// std::runtime_error.
void Save(const tensorflow::GraphDef& def, const std::string& path);

// The name of the resource of the data that `node` declares: its shared_name,
// or the name of the node without one. None if it declares none: only a node
// of VarHandleOp or VariableV2 does, in the graph, not in a function.
std::optional<std::string> ResourceName(const tensorflow::NodeDef& node);

// Whether `name` is a scope of `nodes`: some node is in it, such as
// "dense/MatMul" in "dense". "" is the whole of `nodes`.
bool IsScope(const NodeIndex& nodes, const std::string& name);

// The node or argument of an input: "x" for "x", "x:1", "^x", and "mul" for
// "mul:z:0" in the body of a function.
std::string InputNode(const std::string& input);

// Whether an input in the body of a function is an argument: "x", not
// "mul:z:0" or "^x".
bool IsArgument(const std::string& input);

} // namespace tfvfs::schema
