// empiric node consumers [-r] <node>...: the files of the nodes that take a
// node as an input, such as nodes/y.pbtxt for nodes/x.pbtxt, one per line, so
// that `cat $(empiric node consumers nodes/x.pbtxt)` works. --recursive gives the
// consumers of the consumers too. A control input (^x) counts.
//
// The inputs of a node are in its file; its consumers are in the files of
// all the others. So it reads graph.pbtxt once, one version of the graph,
// instead of every node file.

#pragma once

#include <CLI/CLI.hpp>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "client/client.h"
#include "definition/definition.h"
#include "layout/layout.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric {

// What only empiric node consumers uses.
namespace consumers {

// The names of the consumers of each node of an area, in the order of the
// area, each once.
using Consumers = std::map<std::string, std::vector<std::string>>;

// The consumers in the area of a node: the graph, or the body of `function`.
// Throws std::runtime_error when there is no such function.
inline Consumers Of(const tensorflow::GraphDef& def, const std::string& function) {
    const google::protobuf::RepeatedPtrField<tensorflow::NodeDef>* nodes = &def.node();
    if (!function.empty()) {
        nodes = nullptr;
        for (const tensorflow::FunctionDef& f : def.library().function()) {
            if (f.signature().name() == function) {
                nodes = &f.node_def();
            }
        }
        if (nodes == nullptr) {
            throw std::runtime_error("no function " + function);
        }
    }
    Consumers consumers;
    std::set<std::string> names;
    for (const tensorflow::NodeDef& node : *nodes) {
        names.insert(node.name());
    }
    for (const tensorflow::NodeDef& node : *nodes) {
        std::set<std::string> seen;
        for (const std::string& input : node.input()) {
            // In a body, "x" is an argument, not a node.
            if (!function.empty() && definition::IsArgument(input)) {
                continue;
            }
            const std::string from = definition::InputNode(input);
            if (seen.insert(from).second) {
                consumers[from].push_back(node.name());
            }
        }
    }
    // A node with none is there too, so a name that is not there is told
    // apart.
    for (const std::string& name : names) {
        consumers[name];
    }
    return consumers;
}

} // namespace consumers

inline CLI::App* EmpiricNodeConsumers(CLI::App& node) {
    CLI::App* command = node.add_subcommand(
        "consumers",
        "the files of the nodes that take a node as an input, one per line;\n"
        "a control input counts"
    );
    // The values live as long as the command: its callback holds them.
    auto recursive = std::make_shared<bool>(false);
    auto files = std::make_shared<std::vector<std::string>>();
    command
        ->add_flag("-r,--recursive", *recursive, "the consumers of the consumers too, each once");
    command->add_option("node", *files, "a node file of a mount")->type_name("<node>")->required();
    command->callback([recursive, files] {
        namespace fs = std::filesystem;
        std::set<fs::path> printed;
        for (const std::string& file : *files) {
            const bool relative = fs::path(file).is_relative();
            const client::NodeFile start = client::Locate(file);
            const std::string& function = start.location.function;
            const consumers::Consumers all = consumers::Of(client::ReadGraph(start.root), function);
            if (!all.contains(start.location.name)) {
                throw std::runtime_error(file + ": no such node in the graph");
            }
            std::deque<std::string> queue = {start.location.name};
            std::set<std::string> visited = {start.location.name};
            while (!queue.empty()) {
                const std::string name = queue.front();
                queue.pop_front();
                for (const std::string& consumer : all.at(name)) {
                    const fs::path path = start.root / layout::NodePath(function, consumer);
                    if (printed.insert(path).second) {
                        std::printf("%s\n", client::Display(path, relative).c_str());
                    }
                    if (*recursive && visited.insert(consumer).second) {
                        queue.push_back(consumer);
                    }
                }
            }
        }
    });
    return command;
}

} // namespace empiric
