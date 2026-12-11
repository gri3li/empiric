// A computational graph, read from a GraphDef of TensorFlow, with the functions
// of its library. The header does not include TensorFlow, so the code that uses
// it builds fast.

#ifndef TFVFS_GRAPH_GRAPH_H_
#define TFVFS_GRAPH_GRAPH_H_

#include <string>
#include <utility>
#include <vector>

namespace tfvfs {

// Name and value pairs, sorted by name.
using Pairs = std::vector<std::pair<std::string, std::string>>;

struct Node {
    std::string name; // with the scopes: "dense/MatMul"
    std::string op;
    Pairs attrs; // values in the text format of an AttrValue
    // As in the GraphDef: "x", "x:1", "^x"; the order matters. In a function,
    // "x" is an argument and "mul:z:0" an output of a node.
    std::vector<std::string> inputs;
    std::string definition; // the node in the text format of a GraphDef
    // The functions of the library the node calls: by an attribute, such as
    // "f" or "then_branch" ("branches.0" in a list), or by "op", when the
    // operation is a function.
    Pairs calls;
};

struct Function {
    std::string name;
    std::string signature; // an OpDef in the text format
    Pairs attrs;
    Pairs args; // the input arguments, as ArgDef in the text format
    Pairs results; // output and its source: "mul:z:0", or "x" for an argument
    std::vector<Node> nodes;
    std::string definition; // the function in the text format of a GraphDef
};

struct Graph {
    std::vector<Node> nodes;
    std::vector<Function> functions; // the library
};

// The GraphDef in `path`: text if the name ends in .pbtxt, binary otherwise.
// Throws std::runtime_error.
Graph LoadGraph(const std::string& path);

// The name of the node or argument of an input: "x" for "x", "x:1", "^x".
std::string InputNode(const std::string& input);

// Whether an input in a function is one of its arguments.
bool IsArgument(const std::string& input);

} // namespace tfvfs

#endif
