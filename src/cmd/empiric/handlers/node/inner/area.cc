#include "cmd/empiric/handlers/node/inner/area.h"

#include <utility>

#include "inner/definition/text_formatter.h"
#include "inner/layout/location.h"

namespace empiric::cmd::empiric::handlers::node {

    const std::vector<std::string> Area::kFields =
        {"name", "op", "type", "shape", "device", "file", "comment"};

    Area::Area(
        tensorflow::GraphDef def,
        std::filesystem::path root,
        std::string function,
        bool relative,
        const OutputFormatter& outputs,
        const inner::client::PathFormatter& paths
    )
        : def_(std::move(def))
        , root_(std::move(root))
        , function_(std::move(function))
        , relative_(relative)
        , outputs_(&outputs)
        , paths_(&paths) {
        for (const tensorflow::NodeDef& node : def_.node()) {
            nodes_[node.name()] = &node;
        }
    }

    std::string Area::File(const std::string& name) const {
        return paths_->Format(
            root_ / ::empiric::inner::layout::Location::NodePath(function_, name),
            relative_
        );
    }

    std::string Area::Value(const std::string& name, const std::string& field) const {
        if (!Has(name)) {
            return field == "name" ? name : field == "file" ? File(name) : "-";
        }
        const tensorflow::NodeDef& node = Node(name);
        std::string value;
        if (field == "name") {
            value = name;
        } else if (field == "op") {
            value = node.op();
        } else if (field == "type") {
            value = outputs_->Type(node);
        } else if (field == "shape") {
            value = outputs_->Shape(node);
        } else if (field == "device") {
            value = node.device();
        } else if (field == "file") {
            value = File(name);
        } else if (field == "comment") {
            const auto it = node.attr().find(::empiric::inner::definition::TextFormatter::kComment);
            if (it != node.attr().end()) {
                value = it->second.s();
            }
        }

        return value.empty() ? "-" : value;
    }

    std::string Area::Values(
        const std::string& name,
        const std::vector<std::string>& fields
    ) const {
        std::string line;
        for (const std::string& field : fields) {
            // The first line of a value of many, a comment, so a node is a line.
            const std::string value = Value(name, field);
            line += (line.empty() ? "" : "\t") + value.substr(0, value.find('\n'));
        }

        return line;
    }

}
