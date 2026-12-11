#include "graph/graph.h"

namespace tfvfs {

const std::vector<Node>& Graph() {
    // y = x * w
    static const std::vector<Node> graph = {
        {"x", "Placeholder", {{"dtype", "float"}}, {}},
        {"w", "Const", {{"dtype", "float"}, {"value", "2"}}, {}},
        {"y", "Mul", {{"T", "float"}}, {"x", "w"}},
    };
    return graph;
}

std::string NodeDefinition(const Node& node) {
    std::string text = "op: " + node.op + "\n";
    for (const auto& [name, value] : node.attrs) {
        text += name + ": " + value + "\n";
    }
    if (!node.inputs.empty()) {
        text += "inputs:\n";
        for (const std::string& input : node.inputs) {
            text += "  " + input + "\n";
        }
    }
    return text;
}

} // namespace tfvfs
