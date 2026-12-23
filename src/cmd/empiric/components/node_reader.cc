#include "cmd/empiric/components/node_reader.h"

#include <stdexcept>
#include <utility>

#include "client/client.h"
#include "definition/definition.h"
#include "walk/walk.h"

namespace empiric {

NodeReader::Node NodeReader::Read(const std::string& file) {
    const client::NodeFile located = client::Locate(file);
    if (!graphs_.contains(located.root)) {
        graphs_[located.root] = client::ReadGraph(located.root);
    }
    Node node{
        NodeArea(
            walk::Area(graphs_.at(located.root), located.location.function),
            located.root,
            located.location.function,
            std::filesystem::path(file).is_relative()
        ),
        located.location.name
    };
    if (!node.area.Has(node.name)) {
        throw std::runtime_error(file + ": no such node in the graph");
    }
    return node;
}

std::set<std::string>
NodeReader::Fed(const NodeArea& area, const std::vector<std::string>& inputs) const {
    std::set<std::string> fed;
    for (const std::string& input : inputs) {
        const std::string given = definition::InputNode(input.substr(0, input.find('=')));
        if (!area.Has(given)) {
            std::string message = "--input " + input;
            message += ": no node " + given;
            throw std::invalid_argument(message);
        }
        fed.insert(given);
    }
    return fed;
}

} // namespace empiric
