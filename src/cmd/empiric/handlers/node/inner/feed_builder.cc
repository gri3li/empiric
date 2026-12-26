#include "cmd/empiric/handlers/node/inner/feed_builder.h"

#include <deque>
#include <map>

#include "inner/definition/input.h"

namespace empiric::cmd::empiric::handlers::node {

    std::vector<const tensorflow::NodeDef*> FeedBuilder::Build(
        const tensorflow::GraphDef& def,
        const std::vector<std::string>& starts,
        const std::set<std::string>& fed
    ) const {
        std::map<std::string, const tensorflow::NodeDef*> nodes;
        for (const tensorflow::NodeDef& node : def.node()) {
            nodes[node.name()] = &node;
        }
        std::set<std::string> needed;
        std::set<std::string> visited;
        std::deque<std::string> queue;
        for (const std::string& start : starts) {
            if (visited.insert(start).second) {
                queue.push_back(start);
            }
        }
        while (!queue.empty()) {
            const std::string name = queue.front();
            queue.pop_front();
            if (fed.contains(name)) {
                continue;
            }
            const auto it = nodes.find(name);
            if (it == nodes.end()) {
                continue; // an input of no node: the run tells of it
            }
            const tensorflow::NodeDef& node = *it->second;
            if (node.op() == "Placeholder" || node.op() == "PlaceholderV2") {
                needed.insert(name);
            }
            for (const std::string& input : node.input()) {
                const std::string from = ::empiric::inner::definition::Input::Node(
                    input.starts_with('^') ? input.substr(1) : input
                );
                if (visited.insert(from).second) {
                    queue.push_back(from);
                }
            }
        }
        std::vector<const tensorflow::NodeDef*> placeholders;
        for (const tensorflow::NodeDef& node : def.node()) {
            if (needed.contains(node.name())) {
                placeholders.push_back(&node);
            }
        }

        return placeholders;
    }

}
