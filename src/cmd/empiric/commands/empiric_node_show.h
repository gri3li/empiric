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
//   comment y is x times w.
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
// --inputs, --consumers and --feeds show only those parts. --level gives the
// levels of inputs and consumers, 1 by default, --recursive all of them. --field prints
// the values of fields, a line per node, for a script, never painted. The
// block has no file: it is the one given, and --field file gives it. With --color,
// the labels and parts are as they are, the values painted, - faint
// (src/lib/style).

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
#include <string_view>
#include <utility>
#include <vector>

#include "../nodes.h"
#include "client/client.h"
#include "definition/definition.h"
#include "layout/layout.h"
#include "style/style.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "walk/walk.h"

namespace empiric {

// What only empiric node show uses.
namespace node_show {

// A line of a part: what goes before the node, the edge to it, and what goes
// after: (↑) for a node shown before, (fed) for one of --input, … for one
// with more below than --level shows.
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

// A value of many lines, a comment, under the column of the values of the
// block: each line past the first after 8 spaces, an empty one empty.
inline std::string Indent(const std::string& value) {
    std::string text;
    size_t start = 0;
    for (size_t end = value.find('\n'); end != std::string::npos; end = value.find('\n', start)) {
        text += value.substr(start, end - start) + "\n";
        start = end + 1;
        if (start < value.size() && value[start] != '\n') {
            text += std::string(8, ' ');
        }
    }
    return text + value.substr(start);
}

// `text` painted on stdout as `role`.
inline std::string Paint(style::Role role, std::string_view text) {
    return style::Paint(style::Stream::kOut, role, text);
}

// The op, type and shape of a node, as Area::Summary(), each in its color.
inline std::string Summary(const nodes::Area& area, const std::string& name) {
    const tensorflow::NodeDef& node = area.Node(name);
    std::string text = Paint(style::Role::kOp, node.op());
    for (const auto& [role, part] :
         {std::pair{style::Role::kType, walk::TypeOf(node)},
          std::pair{style::Role::kValue, walk::ShapeOf(node)}}) {
        if (!part.empty()) {
            text += " " + Paint(role, part);
        }
    }
    return text;
}

// A line as drawn: the file, then the op, type and shape. With --color, the
// branches and marks faint, ^ too, the file a path; an output after it, :1, a
// value. The trees keep these colors of their own, for now.
inline std::string Text(const nodes::Area& area, const Line& line) {
    const std::string& name = line.edge.node;
    const std::string text = Paint(style::Role::kTree, line.lead + line.edge.before) +
        Paint(style::Role::kPath, area.File(name)) + Paint(style::Role::kValue, line.edge.after);
    if (line.again) {
        return text + " " + Paint(style::Role::kTree, "(↑)");
    }
    std::string marks;
    if (line.fed) {
        marks += " " + Paint(style::Role::kTree, "(fed)");
    }
    if (line.more) {
        marks += " " + Paint(style::Role::kTree, "…");
    }
    return text + "  " + Summary(area, name) + marks;
}

// A line of the block of fields, "op      Mul": the label as is, the value
// painted, - faint; a comment of many lines a line at a time, then indented
// (Indent).
inline std::string Field(const std::string& field, const std::string& value) {
    const style::Role role = value == "-" ? style::Role::kNone : style::Role::kValue;
    std::string painted;
    size_t start = 0;
    for (size_t end = value.find('\n'); end != std::string::npos; end = value.find('\n', start)) {
        painted += Paint(role, value.substr(start, end - start)) + "\n";
        start = end + 1;
    }
    return style::Label(field, 8) + Indent(painted + Paint(role, value.substr(start)));
}

// The lines of a part of the node `name`: "inputs", "consumers" or "feeds".
inline std::vector<Line> Part(
    const nodes::Area& area,
    const std::string& part,
    const std::string& name,
    const std::set<std::string>& fed,
    int depth
) {
    std::vector<Line> lines;
    if (part == "feeds") {
        const std::vector<const tensorflow::NodeDef*> feeds = walk::Feeds(area.Def(), {name}, fed);
        for (size_t i = 0; i < feeds.size(); ++i) {
            lines.push_back({i + 1 == feeds.size() ? "└─ " : "├─ ", {feeds[i]->name(), "", ""}});
        }
        return lines;
    }
    const bool consumers = part == "consumers";
    std::set<std::string> opened = {name};
    Draw(
        walk::Edges(area.Def(), consumers),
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
        // One value an --input, so that the next argument is a node.
        ->allow_extra_args(false);
    const nodes::Selection fields =
        nodes::AddField(command, "a line per node of the parts given or the node");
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
            const nodes::Area shown(
                walk::Area(graphs.at(located.root), located.location.function),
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
                    std::string message = "--input " + input;
                    message += ": no node " + given;
                    throw CLI::ValidationError(message);
                }
                fed.insert(given);
            }
            if (!fields->empty()) {
                // A line per node: of the parts given, else the node itself;
                // each once.
                std::vector<std::string> listed;
                if (!chosen) {
                    listed.push_back(name);
                }
                for (const char* part : {"inputs", "consumers", "feeds"}) {
                    if (parts->at(part)) {
                        for (const node_show::Line& line :
                             node_show::Part(shown, part, name, fed, depth)) {
                            listed.push_back(line.edge.node);
                        }
                    }
                }
                for (const std::string& one : listed) {
                    const std::string text = shown.Values(one, *fields);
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
                for (const std::string& field : nodes::kFields) {
                    // The file is the one given: --field file gives it, for a
                    // script.
                    if (field == "file") {
                        continue;
                    }
                    std::printf("%s\n", node_show::Field(field, shown.Value(name, field)).c_str());
                }
                blank = true;
            }
            for (const char* part : {"inputs", "consumers", "feeds"}) {
                if (chosen && !parts->at(part)) {
                    continue;
                }
                std::printf("%s%s\n", blank ? "\n" : "", part);
                blank = true;
                const std::vector<node_show::Line> lines =
                    node_show::Part(shown, part, name, fed, depth);
                if (lines.empty()) {
                    std::printf("%s\n", node_show::Paint(style::Role::kNone, "-").c_str());
                }
                for (const node_show::Line& line : lines) {
                    std::printf("%s\n", node_show::Text(shown, line).c_str());
                }
            }
        }
    });
    return command;
}

} // namespace empiric
