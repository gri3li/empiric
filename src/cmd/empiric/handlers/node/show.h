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
// (inner::text::Colorizer).

#pragma once

#include <CLI/CLI.hpp>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/area_extractor.h"
#include "cmd/empiric/handlers/node/inner/details_printer.h"
#include "cmd/empiric/handlers/node/inner/edge_builder.h"
#include "cmd/empiric/handlers/node/inner/feed_builder.h"
#include "cmd/empiric/handlers/node/inner/field_option.h"
#include "cmd/empiric/handlers/node/inner/output_formatter.h"
#include "cmd/empiric/handlers/node/inner/reader.h"
#include "cmd/empiric/handlers/node/inner/tree_builder.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "inner/definition/text_parser.h"
#include "inner/op/registry.h"
#include "inner/text/color_mode.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::node {

inline CLI::App* Show(CLI::App& node, const ::empiric::inner::text::ColorMode& color_mode) {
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
    const FieldOption field_option;
    const FieldOption::Selection fields =
        field_option.AddTo(command, "a line per node of the parts given or the node");
    command->callback([files, level, levels, recursive, parts, inputs, fields, &color_mode] {
        const ::empiric::inner::definition::TextParser text_parser;
        // Not CLI11's excludes(), which --help would print.
        if (*recursive && levels->count() > 0) {
            throw CLI::ValidationError("-L and -R: one or the other");
        }
        std::set<std::string> chosen;
        for (const auto& [part, given] : *parts) {
            if (given) {
                chosen.insert(part);
            }
        }
        const ::empiric::inner::op::Registry registry;
        const AreaExtractor areas;
        const OutputFormatter outputs(registry);
        const inner::client::Locator locator;
        const inner::client::Reader mount_reader(text_parser);
        const inner::client::PathFormatter paths;
        Reader reader(areas, outputs, locator, mount_reader, paths);
        const EdgeBuilder edges;
        const FeedBuilder feeds;
        const TreeBuilder builder(edges, feeds);
        const ::empiric::inner::text::Colorizer colorizer(color_mode.Out());
        DetailsPrinter printer(
            builder,
            outputs,
            colorizer,
            {.parts = chosen, .depth = *recursive ? -1 : *level, .fields = *fields}
        );

        for (const std::string& file : *files) {
            const Reader::Node node = reader.Read(file);
            std::set<std::string> fed;
            try {
                fed = reader.Fed(node.area, *inputs);
            } catch (const std::invalid_argument& error) {
                throw CLI::ValidationError(error.what());
            }
            printer.Print(node.area, node.name, fed);
        }
    });
    return command;
}

} // namespace empiric::cmd::empiric::handlers::node
