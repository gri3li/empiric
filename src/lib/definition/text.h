// The text of the files of a graph: a node and graph.pbtxt, with the comment
// of a node as lines of # above it. The comment is kept in the GraphDef, as
// the attribute _comment of the node, which TensorFlow does not check.

#pragma once

#include <string>

#include "google/protobuf/message.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::definition {

// The attribute of a node that holds its comment, a string.
extern const char kComment[];

// The text format of the files: as TextFormat, but a message goes on one line
// when the line fits in 80 columns, with its indent; otherwise it is open, and
// so on for its fields. Text in UTF-8 stays as it is, not in octal escapes.
//
//   attr { key: "T" value { type: DT_FLOAT } }

// The fields of a message in that format, such as a FunctionDef.
std::string MessageText(const google::protobuf::Message& message);

// A node in that format, as in graph.pbtxt: its comment as lines of #, then
// `node { ... }`, always open; without its times (times.h).
std::string NodeText(const tensorflow::NodeDef& node);

// A node from its text: `node { ... }`, as NodeText() gives, or the fields of
// a NodeDef alone. The lines of # at the top, after a shebang, are its
// comment; with none, the node has the _comment of the text, if any. Throws
// std::invalid_argument, "line:column: message", if the text is neither, or
// has more than one node.
tensorflow::NodeDef ParseNode(const std::string& text);

// A FunctionDef from its text, as MessageText() gives it, for the file of a
// function. Throws std::invalid_argument, as ParseNode().
tensorflow::FunctionDef ParseFunction(const std::string& text);

// A graph in that format, the comment of each node right above it. The
// times of the nodes (times.h) are left out, as in NodeText(), unless `times`:
// so Save() writes them, and a mount shows none.
std::string GraphText(const tensorflow::GraphDef& def, bool times = false);

// A graph from its text. The lines of # right above `node {` are the comment
// of that node; a blank line between them parts them, as above a comment of
// the whole file, which is not kept. Throws std::invalid_argument, as
// ParseNode().
tensorflow::GraphDef ParseGraph(const std::string& text);

} // namespace empiric::definition
