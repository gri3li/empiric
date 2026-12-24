#include "inner/definition/resource.h"

#include <set>

namespace empiric::inner::definition {

    std::optional<std::string> Resource::Name(const tensorflow::NodeDef& node) {
        static const std::set<std::string> kVariables = {"VarHandleOp", "VariableV2"};
        static const std::set<std::string> kTables = {
            "HashTableV2",
            "MutableHashTableV2",
            "MutableHashTableOfTensorsV2",
        };
        static const std::set<std::string> kIterators = {"IteratorV2", "Iterator"};
        const auto attr = [&](const std::string& name) {
            const auto it = node.attr().find(name);

            return it == node.attr().end() ? tensorflow::AttrValue() : it->second;
        };
        if (!attr("shared_name").s().empty()) {
            const std::string& op = node.op();
            if (kVariables.contains(op) || kTables.contains(op) || kIterators.contains(op)) {
                return attr("shared_name").s();
            }

            return std::nullopt;
        }
        // Without a shared_name: a variable takes the name of its node, and so does
        // a table with use_node_name_sharing; the others are of their session.
        if (kVariables.contains(node.op()) ||
            (kTables.contains(node.op()) && attr("use_node_name_sharing").b())) {
            return node.name();
        }

        return std::nullopt;
    }

}
