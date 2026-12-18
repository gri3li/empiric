#include "nodes.h"

#include <utility>

#include "client/client.h"
#include "definition/text.h"
#include "layout/layout.h"
#include "walk/walk.h"

namespace empiric::nodes {

const std::vector<std::string> kFields =
    {"name", "op", "type", "shape", "device", "file", "comment"};

Selection AddField(CLI::App* command, const std::string& lines) {
    auto fields = std::make_shared<std::vector<std::string>>();
    std::string names;
    for (const std::string& field : kFields) {
        names += (names.empty() ? "" : ", ") + field;
    }
    command
        ->add_option(
            "-o,--field",
            *fields,
            "Print only the values of these fields, " + lines + ": " + names
        )
        ->type_name("<field>")
        // One value an -o, so that the next argument is not a field; all of
        // them kept, a,b as a and b.
        ->allow_extra_args(false)
        ->delimiter(',')
        ->check(CLI::IsMember(kFields).description(""));
    return fields;
}

Area::Area(
    tensorflow::GraphDef def,
    std::filesystem::path root,
    std::string function,
    bool relative
)
    : def_(std::move(def))
    , root_(std::move(root))
    , function_(std::move(function))
    , relative_(relative) {
    for (const tensorflow::NodeDef& node : def_.node()) {
        nodes_[node.name()] = &node;
    }
}

std::string Area::File(const std::string& name) const {
    return client::Display(root_ / layout::NodePath(function_, name), relative_);
}

std::string Area::Directory(const std::string& scope) const {
    std::filesystem::path path = root_ / (function_.empty() ? "nodes" : "functions/" + function_);
    if (!scope.empty()) {
        path /= scope;
    }
    return client::Display(path, relative_) + "/";
}

std::string Area::Value(const std::string& name, const std::string& field) const {
    const tensorflow::NodeDef& node = Node(name);
    std::string value;
    if (field == "name") {
        value = name;
    } else if (field == "op") {
        value = node.op();
    } else if (field == "type") {
        value = walk::TypeOf(node);
    } else if (field == "shape") {
        value = walk::ShapeOf(node);
    } else if (field == "device") {
        value = node.device();
    } else if (field == "file") {
        value = File(name);
    } else if (field == "comment") {
        const auto it = node.attr().find(definition::kComment);
        if (it != node.attr().end()) {
            value = it->second.s();
        }
    }
    return value.empty() ? "-" : value;
}

std::string Area::Values(const std::string& name, const std::vector<std::string>& fields) const {
    std::string line;
    for (const std::string& field : fields) {
        // The first line of a value of many, a comment, so a node is a line.
        const std::string value = Value(name, field);
        line += (line.empty() ? "" : "\t") + value.substr(0, value.find('\n'));
    }
    return line;
}

std::string Area::Summary(const std::string& name) const {
    const tensorflow::NodeDef& node = Node(name);
    std::string text = node.op();
    for (const std::string& part : {walk::TypeOf(node), walk::ShapeOf(node)}) {
        if (!part.empty()) {
            text += " " + part;
        }
    }
    return text;
}

} // namespace empiric::nodes
