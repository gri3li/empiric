#include "cmd/empiric/handlers/node/inner/reader.h"

#include <stdexcept>
#include <utility>

#include "client/client.h"
#include "definition/definition.h"

namespace empiric::cmd::empiric::handlers::node {

Reader::Node Reader::Read(const std::string& file) {
    const client::NodeFile located = client::Locate(file);
    if (!graphs_.contains(located.root)) {
        graphs_[located.root] = client::ReadGraph(located.root);
    }
    Node node{
        Area(
            areas_.Extract(graphs_.at(located.root), located.location.function),
            located.root,
            located.location.function,
            std::filesystem::path(file).is_relative(),
            outputs_
        ),
        located.location.name
    };
    if (!node.area.Has(node.name)) {
        throw std::runtime_error(file + ": no such node in the graph");
    }
    return node;
}

client::NodeFile Reader::Locate(const std::string& file, const tensorflow::GraphDef& graph) const {
    client::NodeFile located = client::Locate(file);
    const std::string& function = located.location.function;
    if (!function.empty()) {
        bool found = false;
        for (const tensorflow::FunctionDef& f : graph.library().function()) {
            found = found || f.signature().name() == function;
        }
        if (!found) {
            throw std::runtime_error(
                file + ": no function " + function + "; mkdir library/" + function + " makes it"
            );
        }
    }
    return located;
}

std::set<std::string> Reader::Fed(const Area& area, const std::vector<std::string>& inputs) const {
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

} // namespace empiric::cmd::empiric::handlers::node
