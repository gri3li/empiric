// A computational graph, read from a GraphDef of TensorFlow. The header does not
// include TensorFlow, so the code that uses it builds fast.

#ifndef TFVFS_GRAPH_GRAPH_H_
#define TFVFS_GRAPH_GRAPH_H_

#include <string>
#include <utility>
#include <vector>

namespace tfvfs {

struct Node {
    std::string name; // with the scopes: "dense/MatMul"
    std::string op;
    // Name and value, by name; the value is in the text format of an AttrValue.
    std::vector<std::pair<std::string, std::string>> attrs;
    // As in the GraphDef: "x", "x:1", "^x"; the order matters.
    std::vector<std::string> inputs;
    std::string definition; // the node in the text format of a GraphDef
};

// The nodes of the GraphDef in `path`: text if the name ends in .pbtxt, binary
// otherwise. Throws std::runtime_error.
std::vector<Node> LoadGraph(const std::string& path);

// The name of the node of an input: "x" for "x", "x:1" and "^x".
std::string InputNode(const std::string& input);

} // namespace tfvfs

#endif
