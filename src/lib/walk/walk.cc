#include "walk.h"

#include <deque>
#include <optional>
#include <stdexcept>

#include "definition/definition.h"
#include "inner/op/registry.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::walk {

std::map<std::string, std::vector<Edge>> Edges(const tensorflow::GraphDef& def, bool consumers) {
    std::map<std::string, std::vector<Edge>> edges;
    for (const tensorflow::NodeDef& node : def.node()) {
        edges[node.name()];
    }
    for (const tensorflow::NodeDef& node : def.node()) {
        std::set<std::string> seen;
        for (const std::string& input : node.input()) {
            const bool control = input.starts_with('^');
            const std::string from = definition::InputNode(control ? input.substr(1) : input);
            if (!consumers) {
                std::string after = control ? "" : input.substr(from.size());
                if (after == ":0") {
                    after.clear();
                }
                edges[node.name()].push_back({from, control ? "^" : "", after});
            } else if (seen.insert(from).second) {
                edges[from].push_back({node.name(), "", ""});
            }
        }
    }
    return edges;
}

tensorflow::GraphDef Area(const tensorflow::GraphDef& def, const std::string& function) {
    if (function.empty()) {
        return def;
    }
    for (const tensorflow::FunctionDef& f : def.library().function()) {
        if (f.signature().name() != function) {
            continue;
        }
        tensorflow::GraphDef area;
        for (const tensorflow::NodeDef& node : f.node_def()) {
            tensorflow::NodeDef* copy = area.add_node();
            *copy = node;
            copy->clear_input();
            for (const std::string& input : node.input()) {
                if (!definition::IsArgument(input)) {
                    copy->add_input(input);
                }
            }
        }
        return area;
    }
    throw std::runtime_error("no function " + function);
}

std::vector<const tensorflow::NodeDef*> Feeds(
    const tensorflow::GraphDef& def,
    const std::vector<std::string>& starts,
    const std::set<std::string>& fed
) {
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
            continue; // checked graphs have none such
        }
        const tensorflow::NodeDef& node = *it->second;
        if (node.op() == "Placeholder" || node.op() == "PlaceholderV2") {
            needed.insert(name);
        }
        for (const std::string& input : node.input()) {
            const std::string from =
                definition::InputNode(input.starts_with('^') ? input.substr(1) : input);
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

std::string TypeOf(const tensorflow::NodeDef& node) {
    // The OpDef of each op, once: the registry is asked by a graph of its own.
    static std::map<std::string, std::optional<tensorflow::OpDef>> defs;
    auto it = defs.find(node.op());
    if (it == defs.end()) {
        std::optional<tensorflow::OpDef> def;
        try {
            def = inner::op::Registry().Get(node.op());
        } catch (const std::runtime_error&) {
            def.reset(); // a function called as an op: its outputs are not told
        }
        it = defs.emplace(node.op(), def).first;
    }
    if (!it->second || it->second->output_arg().empty()) {
        return "";
    }
    const tensorflow::OpDef::ArgDef& arg = it->second->output_arg(0);
    if (arg.type() != tensorflow::DT_INVALID) {
        return tensorflow::DataTypeString(arg.type());
    }
    const std::string& name = arg.type_attr().empty() ? arg.type_list_attr() : arg.type_attr();
    const auto value = node.attr().find(name);
    if (value == node.attr().end()) {
        return "";
    }
    if (value->second.value_case() == tensorflow::AttrValue::kType) {
        return tensorflow::DataTypeString(value->second.type());
    }
    if (value->second.has_list() && value->second.list().type_size() > 0) {
        return tensorflow::DataTypeString(value->second.list().type(0));
    }
    return "";
}

std::string ShapeOf(const tensorflow::NodeDef& node) {
    // A handle, as of VarHandleOp, is a scalar: its `shape` is of the value.
    const std::string type = TypeOf(node);
    const auto it = node.attr().find("shape");
    if (type.empty() || type == "resource" || it == node.attr().end() || !it->second.has_shape()) {
        return "";
    }
    if (it->second.shape().unknown_rank()) {
        return "?";
    }
    std::string text = "[";
    for (const tensorflow::TensorShapeProto::Dim& dim : it->second.shape().dim()) {
        text += (text.size() > 1 ? " " : "") +
            (dim.size() < 0 ? std::string("?") : std::to_string(dim.size()));
    }
    return text + "]";
}

} // namespace empiric::walk
