// The nodes around a node of a graph: its inputs, its consumers, and the
// placeholders a run of it needs, with what a node tells of its output, its
// type and its shape. For empiric node show and the hint of empiric node run.

#pragma once

#include <map>
#include <set>
#include <string>
#include <vector>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::walk {

// An edge from a node: the node it goes to, and what goes around its name: ^
// before a control input, :1 after an input of output 1.
struct Edge {
    std::string node;
    std::string before;
    std::string after;
};

// The edges of each node of `def`: its inputs, in their order, or with
// `consumers` the nodes that take it, a control input too, each once, in the
// order of the graph. Every node is there, with none too.
std::map<std::string, std::vector<Edge>> Edges(const tensorflow::GraphDef& def, bool consumers);

// The nodes of an area as a graph: those of `def`, or of the body of the
// function `function` without its arguments, which are no nodes. Throws
// std::runtime_error when there is no such function.
tensorflow::GraphDef Area(const tensorflow::GraphDef& def, const std::string& function);

// The placeholders a run of `starts` needs a value for, in the order of the
// graph. It goes through the inputs, control inputs too, as a run does; a node
// in `fed` has its value given, and what is above it is not gone through. A
// PlaceholderWithDefault needs none.
std::vector<const tensorflow::NodeDef*> Feeds(
    const tensorflow::GraphDef& def,
    const std::vector<std::string>& starts,
    const std::set<std::string>& fed
);

// The type of output 0 of a node, by the OpDef of its op and its attributes:
// float of a Mul of T float, resource of a VarHandleOp; "" for an op with no
// outputs, or one TensorFlow does not know.
std::string TypeOf(const tensorflow::NodeDef& node);

// The shape of the output of a node, by its attribute `shape`, as text of
// src/lib/tensor/: [2 3], [? 3] for an unknown size, [] for a scalar, ? for
// an unknown rank; "" when it has none, or its output has no type or is a
// resource, whose `shape` is of the value it holds.
std::string ShapeOf(const tensorflow::NodeDef& node);

} // namespace empiric::walk
