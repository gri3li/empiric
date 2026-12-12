// A computational graph: a GraphDef of TensorFlow, with the functions of its
// library, and what its nodes mean.

#ifndef TFVFS_GRAPH_GRAPH_H_
#define TFVFS_GRAPH_GRAPH_H_

#include <string>
#include <utility>
#include <vector>

#include "tensorflow/core/framework/graph.pb.h"

namespace tfvfs {

// Name and value pairs, sorted by name.
using Pairs = std::vector<std::pair<std::string, std::string>>;

// The GraphDef in `path`: text if the name ends in .pbtxt, binary otherwise.
// Throws std::runtime_error.
tensorflow::GraphDef LoadGraph(const std::string& path);

// A message in the text format of protobuf, as in a .pbtxt.
std::string Text(const google::protobuf::Message& message);

// An attribute value in short text, such as "type: DT_FLOAT".
std::string AttrText(const tensorflow::AttrValue& value);

// The name of the node or argument of an input: "x" for "x", "x:1", "^x".
std::string InputNode(const std::string& input);

// Whether an input in a function is one of its arguments: "x", not "mul:z:0".
bool IsArgument(const std::string& input);

// The functions of the library the node calls, by what calls them: "op" when
// the operation is a function (`op_is_function`), then the attributes, such as
// "f" or "then_branch" ("branches.0" in a list), sorted by name.
Pairs Calls(const tensorflow::NodeDef& node, bool op_is_function);

} // namespace tfvfs

#endif
