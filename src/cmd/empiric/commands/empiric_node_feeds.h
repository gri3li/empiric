// empiric node feeds <node>... [-i name[=value]]...: the placeholders that a
// run of the nodes needs a value for, one per line, as `name type shape`:
//
//   x float [? 3]
//
// so that `empiric node run` gets an --input for each. It goes through the
// inputs, control inputs too, as a run does; an output given with --input,
// as to `empiric node run`, is fed, and what is above it is not needed. A
// PlaceholderWithDefault needs no value: its default is gone through instead.
// It reads graph.pbtxt once, one version of the graph.

#pragma once

#include <CLI/CLI.hpp>
#include <cstdio>
#include <deque>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "client/client.h"
#include "definition/definition.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/types.h"

namespace empiric {

// What only empiric node feeds uses.
namespace feeds {

// A shape as text of src/lib/tensor/: [2 3], [? 3] for an unknown size, []
// for a scalar, ? for an unknown rank or none.
inline std::string ShapeText(const tensorflow::NodeDef& node) {
    const auto it = node.attr().find("shape");
    if (it == node.attr().end() || !it->second.has_shape() || it->second.shape().unknown_rank()) {
        return "?";
    }
    std::string text = "[";
    for (const tensorflow::TensorShapeProto::Dim& dim : it->second.shape().dim()) {
        text += (text.size() > 1 ? " " : "") +
            (dim.size() < 0 ? std::string("?") : std::to_string(dim.size()));
    }
    return text + "]";
}

inline std::string TypeText(const tensorflow::NodeDef& node) {
    const auto it = node.attr().find("dtype");
    return it == node.attr().end() ? "?" : tensorflow::DataTypeString(it->second.type());
}

// The placeholders that `starts` need, in the order of the graph. A node in
// `fed` is not gone through: its value is given.
inline std::vector<const tensorflow::NodeDef*>
Of(const tensorflow::GraphDef& def,
   const std::vector<std::string>& starts,
   const std::set<std::string>& fed) {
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

} // namespace feeds

inline CLI::App* EmpiricNodeFeeds(CLI::App& node) {
    CLI::App* command = node.add_subcommand(
        "feeds",
        "the placeholders a run of the nodes needs a value for, one per line:\n"
        "name type shape, such as x float [? 3]"
    );
    // The values live as long as the command: its callback holds them.
    auto files = std::make_shared<std::vector<std::string>>();
    auto inputs = std::make_shared<std::vector<std::string>>();
    command->add_option("node", *files, "a node file of nodes/ of a mount")
        ->type_name("<node>")
        ->required();
    command
        ->add_option(
            "-i,--input",
            *inputs,
            "an output with a value already, as --input of empiric node run:\n"
            "x or x=3; what only it needs is not printed"
        )
        ->type_name("<name>[=<value>]");
    command->callback([files, inputs] {
        std::filesystem::path root;
        std::vector<std::string> starts;
        for (const std::string& file : *files) {
            const client::NodeFile node = client::Locate(file);
            if (!node.location.function.empty()) {
                throw std::runtime_error(file + ": a node of a function is not run alone");
            }
            if (!root.empty() && node.root != root) {
                throw std::runtime_error(file + ": of another mount");
            }
            root = node.root;
            starts.push_back(node.location.name);
        }
        const tensorflow::GraphDef def = client::ReadGraph(root);
        std::set<std::string> names;
        for (const tensorflow::NodeDef& node : def.node()) {
            names.insert(node.name());
        }
        for (size_t i = 0; i < starts.size(); ++i) {
            if (!names.contains(starts[i])) {
                throw std::runtime_error((*files)[i] + ": no such node in the graph");
            }
        }
        std::set<std::string> fed;
        for (const std::string& input : *inputs) {
            // x, x:0 or x=3: a node whose output 0 has a value. Only a
            // placeholder or what it alone needs is left out, so x:1 counts
            // as x.
            const std::string name = definition::InputNode(input.substr(0, input.find('=')));
            if (!names.contains(name)) {
                throw CLI::ValidationError("--input " + input + ": no node " + name);
            }
            fed.insert(name);
        }
        for (const tensorflow::NodeDef* node : feeds::Of(def, starts, fed)) {
            std::printf(
                "%s %s %s\n",
                node->name().c_str(),
                feeds::TypeText(*node).c_str(),
                feeds::ShapeText(*node).c_str()
            );
        }
    });
    return command;
}

} // namespace empiric
