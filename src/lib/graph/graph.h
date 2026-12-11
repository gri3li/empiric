// A computational graph. The graph is made up in graph.cc; no TensorFlow yet.

#ifndef TFVFS_GRAPH_GRAPH_H_
#define TFVFS_GRAPH_GRAPH_H_

#include <string>
#include <utility>
#include <vector>

namespace tfvfs {

struct Node {
    std::string name;
    std::string op;
    std::vector<std::pair<std::string, std::string>> attrs; // name, value
    std::vector<std::string> inputs; // names of nodes; the order matters
};

// The nodes of the graph.
const std::vector<Node>& Graph();

// The whole node as one text.
std::string NodeDefinition(const Node& node);

} // namespace tfvfs

#endif
