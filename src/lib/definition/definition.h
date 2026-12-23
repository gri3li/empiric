// The definition, what to compute: a graph of TensorFlow as its GraphDef, with
// indexes of its nodes and functions by name, and the syntax of the inputs of a
// node.

#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::definition {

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
    // The declarations: the resources that the graph declares, by the name of
    // the resource (inner::definition::Resource), each with the node that declares it.
    NodeIndex declarations;
    // The time of the file of the graph when it was loaded, in nanoseconds
    // since the epoch: the times of a node without its own (inner::definition::Times), and of
    // what is not of the graph, such as the file server.
    int64_t loaded = 0;
    // The time of the last change of the graph: of graph.pbtxt and of the
    // directories, as a removal changes them too.
    int64_t changed = 0;
};

// Reads the GraphDef in `path` into graph.def, then calls Reindex(): text if
// the name ends in .pbtxt, binary otherwise. graph.loaded and graph.changed
// are the time of the file. Throws std::runtime_error with the
// message of TensorFlow, which names the file.
void Load(Graph& graph, const std::string& path);

// Makes the indexes of graph.def anew.
void Reindex(Graph& graph);

// Writes `def` to `path` as Load() reads it, the times of the nodes too: text if the name ends in .pbtxt,
// binary otherwise. Atomic: it writes a temporary file next to `path`, then
// renames it, so `path` has the old graph or the new one. Throws
// std::runtime_error.
void Save(const tensorflow::GraphDef& def, const std::string& path);

// `def` without its temporary nodes, those of nodes/tmp/
// (layout::IsTemporary()): the graph as it is saved, and as TensorBoard
// shows it. No other node takes them (inner::definition::Validator).
tensorflow::GraphDef Persistent(const tensorflow::GraphDef& def);

// Whether `name` is a scope of `nodes`: some node is in it, such as
// "dense/MatMul" in "dense". "" is the whole of `nodes`.
bool IsScope(const NodeIndex& nodes, const std::string& name);

} // namespace empiric::definition
