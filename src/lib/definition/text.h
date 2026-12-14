// The text of the files of a graph: a node and graph.pbtxt, with the comment
// of a node as lines of # above it. The comment is kept in the GraphDef, as
// the attribute _comment of the node, which TensorFlow does not check.

#pragma once

#include <string>

#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::definition {

// The attribute of a node that holds its comment, a string.
extern const char kComment[];

// A node in the text format, its comment first, as lines of #.
std::string NodeText(const tensorflow::NodeDef& node);

// A node from its text. The lines of # at the top, after a shebang, are its
// comment; with none, the node has the _comment of the text, if any. Throws
// std::invalid_argument, "line:column: message", if the text is not a NodeDef.
tensorflow::NodeDef ParseNode(const std::string& text);

// A graph in the text format, the comment of each node right above it.
std::string GraphText(const tensorflow::GraphDef& def);

// A graph from its text. The lines of # right above `node {` are the comment
// of that node; a blank line between them parts them, as above a comment of
// the whole file, which is not kept. Throws std::invalid_argument, as
// ParseNode().
tensorflow::GraphDef ParseGraph(const std::string& text);

} // namespace empiric::definition
