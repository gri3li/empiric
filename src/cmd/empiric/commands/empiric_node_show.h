// empiric node show [-L <n> | -R] [--inputs] [--consumers] [--feeds]
// [-i name[=value]]... [-o field]... <node>...: a node and the nodes around
// it, from one version of graph.pbtxt. Its fields, a field a line, as a
// status, then its inputs, its consumers and the placeholders a run of it
// needs, each drawn as a tree, with the op, type and shape of each node:
//
//   name    y
//   op      Mul
//   type    float
//   shape   -
//   device  -
//   file    nodes/y.pbtxt
//
//   inputs
//   ├─ nodes/x.pbtxt  Placeholder float
//   └─ ^nodes/w.pbtxt  Const float
//
//   consumers
//   -
//
//   feeds
//   └─ nodes/x.pbtxt  Placeholder float
//
// --inputs, --consumers and --feeds show only those parts. -L gives the
// levels of inputs and consumers, 1 by default, -R all of them. -o prints
// the values of fields, a line per node, for a script.

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <cstdio>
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
#include "walk/walk.h"

namespace empiric {

// What only empiric node show uses.
namespace node_show {

// The fields of a node, in the order of its block.
inline const std::vector<std::string> kFields = {"name", "op", "type", "shape", "device", "file"};

// A line of a part: what goes before the node, the edge to it, and what goes
// after: (↑) for a node shown before, (fed) for one of --input, … for one
// with more below than -L shows.
struct Line {
    std::string lead;
    walk::Edge edge;
    bool again = false;
    bool fed = false;
    bool more = false;
};

using Edges = std::map<std::string, std::vector<walk::Edge>>;

// The lines below `name` by `edges`, depth first, each node opened once:
// `opened` has those shown. `depth` is the levels to show, -1 for all.
inline void Draw(
    const Edges& edges,
    const std::string& name,
    const std::set<std::string>& fed,
    int depth,
    int level,
    const std::string& lead,
    std::set<std::string>& opened,
    std::vector<Line>& lines
) {
    const std::vector<walk::Edge>& below = edges.at(name);
    for (size_t i = 0; i < below.size(); ++i) {
        const bool last = i + 1 == below.size();
        Line line{lead + (last ? "└─ " : "├─ "), below[i]};
        const std::string& to = below[i].node;
        line.again = !opened.insert(to).second;
        line.fed = !line.again && fed.contains(to);
        const bool open = !line.again && !line.fed && !edges.at(to).empty();
        line.more = open && depth >= 0 && level + 1 >= depth;
        lines.push_back(line);
        if (open && !line.more) {
            Draw(edges, to, fed, depth, level + 1, lead + (last ? "   " : "│  "), opened, lines);
        }
    }
}

// A node and what it needs to be shown: its graph and how its files are
// printed.
class Shown {
public:
    Shown(
        const tensorflow::GraphDef& area,
        std::filesystem::path root,
        std::string function,
        bool relative
    )
        : area_(area)
        , root_(std::move(root))
        , function_(std::move(function))
        , relative_(relative) {
        for (const tensorflow::NodeDef& node : area_.node()) {
            nodes_[node.name()] = &node;
        }
    }

    bool Has(const std::string& name) const { return nodes_.contains(name); }

    std::string File(const std::string& name) const {
        return client::Display(root_ / layout::NodePath(function_, name), relative_);
    }

    // The value of `field` of the node `name`, "-" for none.
    std::string Value(const std::string& name, const std::string& field) const {
        const tensorflow::NodeDef& node = *nodes_.at(name);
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
        }
        return value.empty() ? "-" : value;
    }

    // A line as drawn: the file, then the op, type and shape.
    std::string Text(const Line& line) const {
        const std::string& name = line.edge.node;
        std::string text = line.lead + line.edge.before + File(name) + line.edge.after;
        if (line.again) {
            return text + " (↑)";
        }
        const tensorflow::NodeDef& node = *nodes_.at(name);
        text += "  " + node.op();
        for (const std::string& part : {walk::TypeOf(node), walk::ShapeOf(node)}) {
            if (!part.empty()) {
                text += " " + part;
            }
        }
        return text + (line.fed ? " (fed)" : "") + (line.more ? " …" : "");
    }

    // The lines of a part: "inputs", "consumers" or "feeds".
    std::vector<Line> Part(
        const std::string& part,
        const std::string& name,
        const std::set<std::string>& fed,
        int depth
    ) const {
        std::vector<Line> lines;
        if (part == "feeds") {
            const std::vector<const tensorflow::NodeDef*> feeds = walk::Feeds(area_, {name}, fed);
            for (size_t i = 0; i < feeds.size(); ++i) {
                lines.push_back(
                    {i + 1 == feeds.size() ? "└─ " : "├─ ", {feeds[i]->name(), "", ""}}
                );
            }
            return lines;
        }
        const bool consumers = part == "consumers";
        std::set<std::string> opened = {name};
        Draw(
            walk::Edges(area_, consumers),
            name,
            consumers ? std::set<std::string>() : fed,
            depth,
            0,
            "",
            opened,
            lines
        );
        return lines;
    }

private:
    const tensorflow::GraphDef& area_;
    std::filesystem::path root_;
    std::string function_;
    bool relative_;
    std::map<std::string, const tensorflow::NodeDef*> nodes_;
};

} // namespace node_show

inline CLI::App* EmpiricNodeShow(CLI::App& node) {
    CLI::App* command = node.add_subcommand(
        "show",
        "Print a node with its inputs, consumers and feeds, each drawn as a tree"
    );
    // The values live as long as the command: its callback holds them.
    auto files = std::make_shared<std::vector<std::string>>();
    auto level = std::make_shared<int>(1);
    auto recursive = std::make_shared<bool>(false);
    auto parts = std::make_shared<std::map<std::string, bool>>(
        std::map<std::string, bool>{{"inputs", false}, {"consumers", false}, {"feeds", false}}
    );
    auto inputs = std::make_shared<std::vector<std::string>>();
    auto fields = std::make_shared<std::vector<std::string>>();
    command->add_option("node", *files, "A node file of a mount")->type_name("<node>")->required();
    CLI::Option* levels =
        command
            ->add_option(
                "-L,--level",
                *level,
                "Show this many levels of inputs and consumers; … marks a node with more"
            )
            ->type_name("<n>")
            ->check(CLI::PositiveNumber.description(""));
    command->add_flag("-R,--recursive", *recursive, "Show all the levels of inputs and consumers");
    command->add_flag("--inputs", (*parts)["inputs"], "Show the inputs, the nodes it takes");
    command->add_flag(
        "--consumers",
        (*parts)["consumers"],
        "Show the consumers, the nodes that take it"
    );
    command->add_flag(
        "--feeds",
        (*parts)["feeds"],
        "Show the placeholders a run of it needs a value for"
    );
    command
        ->add_option(
            "-i,--input",
            *inputs,
            "An output with a value already, as --input of node run, not gone through: x or x=3"
        )
        ->type_name("<name>[=<value>]")
        // One value an -i, so that the next argument is a node.
        ->allow_extra_args(false);
    std::string names;
    for (const std::string& field : node_show::kFields) {
        names += (names.empty() ? "" : ", ") + field;
    }
    command
        ->add_option(
            "-o,--field",
            *fields,
            "Print only the values of these fields, a line per node of the parts given or the "
            "node: " +
                names
        )
        ->type_name("<field>")
        // One value an -o, so that the next argument is not a field.
        ->allow_extra_args(false)
        ->delimiter(',')
        ->check(CLI::IsMember(node_show::kFields).description(""));
    command->callback([files, level, levels, recursive, parts, inputs, fields] {
        // Not CLI11's excludes(), which --help would print.
        if (*recursive && levels->count() > 0) {
            throw CLI::ValidationError("-L and -R: one or the other");
        }
        const int depth = *recursive ? -1 : *level;
        const bool chosen =
            std::ranges::any_of(*parts, [](const auto& part) { return part.second; });
        std::map<std::filesystem::path, tensorflow::GraphDef> graphs;
        std::set<std::string> printed;
        bool first = true;
        for (const std::string& file : *files) {
            const client::NodeFile located = client::Locate(file);
            if (!graphs.contains(located.root)) {
                graphs[located.root] = client::ReadGraph(located.root);
            }
            const tensorflow::GraphDef area =
                walk::Area(graphs.at(located.root), located.location.function);
            const node_show::Shown shown(
                area,
                located.root,
                located.location.function,
                std::filesystem::path(file).is_relative()
            );
            const std::string& name = located.location.name;
            if (!shown.Has(name)) {
                throw std::runtime_error(file + ": no such node in the graph");
            }
            std::set<std::string> fed;
            for (const std::string& input : *inputs) {
                // x, x:0 or x=3: a node whose output has a value; x:1 counts
                // as x.
                const std::string given = definition::InputNode(input.substr(0, input.find('=')));
                if (!shown.Has(given)) {
                    throw CLI::ValidationError("--input " + input + ": no node " + given);
                }
                fed.insert(given);
            }
            if (!fields->empty()) {
                // A line per node: of the parts given, else the node itself;
                // each once.
                std::vector<std::string> nodes;
                if (!chosen) {
                    nodes.push_back(name);
                }
                for (const char* part : {"inputs", "consumers", "feeds"}) {
                    if (parts->at(part)) {
                        for (const node_show::Line& line : shown.Part(part, name, fed, depth)) {
                            nodes.push_back(line.edge.node);
                        }
                    }
                }
                for (const std::string& one : nodes) {
                    std::string text;
                    for (const std::string& field : *fields) {
                        text += (text.empty() ? "" : "\t") + shown.Value(one, field);
                    }
                    if (printed.insert(shown.File(one) + "\t" + text).second) {
                        std::printf("%s\n", text.c_str());
                    }
                }
                continue;
            }
            if (!first) {
                std::printf("\n");
            }
            first = false;
            bool blank = false;
            if (!chosen) {
                for (const std::string& field : node_show::kFields) {
                    std::printf("%-7s %s\n", field.c_str(), shown.Value(name, field).c_str());
                }
                blank = true;
            }
            for (const char* part : {"inputs", "consumers", "feeds"}) {
                if (chosen && !parts->at(part)) {
                    continue;
                }
                std::printf("%s%s\n", blank ? "\n" : "", part);
                blank = true;
                const std::vector<node_show::Line> lines = shown.Part(part, name, fed, depth);
                if (lines.empty()) {
                    std::printf("-\n");
                }
                for (const node_show::Line& line : lines) {
                    std::printf("%s\n", shown.Text(line).c_str());
                }
            }
        }
    });
    return command;
}

} // namespace empiric
