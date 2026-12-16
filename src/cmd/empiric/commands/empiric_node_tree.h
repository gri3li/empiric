// empiric node tree [-d depth] [--down] <node>...: the inputs of a node as a
// tree, one file per line, with its op and, when the node tells them, the
// type and the shape of its output:
//
//   nodes/y.pbtxt  AddN float
//   ├─ nodes/x.pbtxt  Placeholder float [? 3]
//   └─ ^nodes/c.pbtxt  NoOp
//
// The files are relative when the first one given is, as with empiric node
// consumers. An input of an output other than 0 is shown as nodes/x.pbtxt:1,
// a control input as ^nodes/x.pbtxt. A node met before is not opened again:
// `nodes/x.pbtxt (↑)`; so a graph that shares its
// nodes stays as long as it is. --depth stops at that many levels, and a node
// with more below ends in `…`. --down shows the consumers instead: the nodes
// that take it. It reads graph.pbtxt once, one version of the graph.

#pragma once

#include <CLI/CLI.hpp>
#include <cstdio>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "client/client.h"
#include "definition/definition.h"
#include "empiric_node_feeds.h"
#include "layout/layout.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/types.h"

namespace empiric {

// What only empiric node tree uses.
namespace tree {

// An edge of the tree: the node it goes to, and what goes around its file:
// ^ before a control input, :1 after an input of output 1.
struct Edge {
    std::string node;
    std::string before;
    std::string after;
};

// The edges of each node of the graph: its inputs, or with `down` its
// consumers, in the order of the graph.
inline std::map<std::string, std::vector<Edge>>
EdgesOf(const tensorflow::GraphDef& def, bool down) {
    std::map<std::string, std::vector<Edge>> edges;
    for (const tensorflow::NodeDef& node : def.node()) {
        edges[node.name()];
    }
    for (const tensorflow::NodeDef& node : def.node()) {
        std::set<std::string> seen;
        for (const std::string& input : node.input()) {
            const bool control = input.starts_with('^');
            const std::string from = definition::InputNode(control ? input.substr(1) : input);
            if (!down) {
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

// The type of the output of a node, from its attributes; "" when they do not
// tell it.
inline std::string TypeOf(const tensorflow::NodeDef& node) {
    for (const char* attr : {"dtype", "T", "DstT", "out_type", "Tout"}) {
        const auto it = node.attr().find(attr);
        if (it != node.attr().end() && it->second.value_case() == tensorflow::AttrValue::kType) {
            return tensorflow::DataTypeString(it->second.type());
        }
    }
    return "";
}

// The shape of the output of a node, from `shape`; "" when it has none.
inline std::string ShapeOf(const tensorflow::NodeDef& node) {
    const auto it = node.attr().find("shape");
    return it == node.attr().end() || !it->second.has_shape() ? "" : feeds::ShapeText(node);
}

class Printer {
public:
    // `file` gives the file of a node, as it is printed.
    Printer(
        const tensorflow::GraphDef& def,
        bool down,
        int depth,
        std::function<std::string(const std::string&)> file
    )
        : edges_(EdgesOf(def, down))
        , depth_(depth)
        , file_(std::move(file)) {
        for (const tensorflow::NodeDef& node : def.node()) {
            nodes_[node.name()] = &node;
        }
    }

    bool Has(const std::string& name) const { return nodes_.contains(name); }

    void Print(const std::string& name) { Line({name, "", ""}, "", "", 0); }

private:
    // One line, `lead` + `branch` + the node, and the lines of what is below
    // it, each after `lead` + what goes under `branch`.
    void Line(const Edge& edge, const std::string& lead, const std::string& branch, int level) {
        const std::string& name = edge.node;
        std::string text = lead + branch + edge.before + file_(name) + edge.after;
        const std::vector<Edge>& below = edges_.at(name);
        const bool again = !printed_.insert(name).second;
        if (again) {
            text += " (↑)";
        } else {
            const tensorflow::NodeDef& node = *nodes_.at(name);
            text += "  " + node.op();
            for (const std::string& part : {TypeOf(node), ShapeOf(node)}) {
                if (!part.empty()) {
                    text += " " + part;
                }
            }
            if (!below.empty() && depth_ >= 0 && level >= depth_) {
                text += " …";
            }
        }
        std::printf("%s\n", text.c_str());
        if (again || (depth_ >= 0 && level >= depth_)) {
            return;
        }
        std::string next = lead;
        if (!branch.empty()) {
            next += branch == "└─ " ? "   " : "│  ";
        }
        for (size_t i = 0; i < below.size(); ++i) {
            const bool last = i + 1 == below.size();
            Line(below[i], next, last ? "└─ " : "├─ ", level + 1);
        }
    }

    std::map<std::string, std::vector<Edge>> edges_;
    std::map<std::string, const tensorflow::NodeDef*> nodes_;
    std::set<std::string> printed_;
    int depth_;
    std::function<std::string(const std::string&)> file_;
};

} // namespace tree

inline void EmpiricNodeTree(CLI::App& node) {
    CLI::App* command = node.add_subcommand(
        "tree",
        "the inputs of a node as a tree, with the op, the type and the shape\n"
        "of each; a node met before is (↑)"
    );
    // The values live as long as the command: its callback holds them.
    auto files = std::make_shared<std::vector<std::string>>();
    auto depth = std::make_shared<int>(-1);
    auto down = std::make_shared<bool>(false);
    command->add_option("node", *files, "a node file of nodes/ of a mount")
        ->type_name("<node>")
        ->required();
    command->add_option("-d,--depth", *depth, "the levels below the node; … marks a node with more")
        ->type_name("<n>")
        ->check(CLI::NonNegativeNumber);
    command->add_flag("--down", *down, "the consumers instead: the nodes that take it");
    command->callback([files, depth, down] {
        std::filesystem::path root;
        std::vector<std::string> names;
        for (const std::string& file : *files) {
            const client::NodeFile node = client::Locate(file);
            if (!node.location.function.empty()) {
                throw std::runtime_error(file + ": a node of a function has no tree yet");
            }
            if (!root.empty() && node.root != root) {
                throw std::runtime_error(file + ": of another mount");
            }
            root = node.root;
            names.push_back(node.location.name);
        }
        const tensorflow::GraphDef def = client::ReadGraph(root);
        // Relative as the first file given, as empiric node consumers.
        const bool relative = std::filesystem::path(files->front()).is_relative();
        tree::Printer printer(def, *down, *depth, [&root, relative](const std::string& name) {
            return client::Display(root / layout::NodePath("", name), relative);
        });
        for (size_t i = 0; i < names.size(); ++i) {
            if (!printer.Has(names[i])) {
                throw std::runtime_error((*files)[i] + ": no such node in the graph");
            }
        }
        for (const std::string& name : names) {
            printer.Print(name);
        }
    });
}

} // namespace empiric
