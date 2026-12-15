// empiric node mk <node> <op> [-i input]... [--attr name=value]...
// [--device device] [--dry-run]: makes a node file of a mount without writing
// its text by hand. It builds the NodeDef, checks it as empiricd does, against
// one version of graph.pbtxt, and prints why it is refused, before it writes
// anything. Then it writes the file, as cp would; --dry-run prints the text
// instead.

#pragma once

#include <CLI/CLI.hpp>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <vector>

#include "attr/attr.h"
#include "client/client.h"
#include "definition/check.h"
#include "definition/text.h"
#include "layout/layout.h"
#include "tensorflow/core/framework/node_def.pb.h"
#include "tensorflow/core/framework/types.pb.h"

namespace empiric {

// What empiric node mk and set share; empiric_node_set.h includes it.
namespace mk {

// The node file `file` of nodes/ and its node. Throws std::runtime_error for
// a file that is not one, such as a node of a function.
inline client::NodeFile NodeOf(const std::string& file) {
    client::NodeFile located = client::Locate(file);
    if (!located.location.function.empty()) {
        throw std::runtime_error(file + ": a node of a function; only nodes/ is changed here");
    }
    return located;
}

// Checks `node` against one version of graph.pbtxt, then writes it to `path`,
// or prints it for `dry_run`: as TensorFlow completes it, with the shebang.
inline void Finish(
    const client::NodeFile& located,
    const std::filesystem::path& path,
    const tensorflow::NodeDef& node,
    bool create,
    bool dry_run
) {
    const tensorflow::NodeDef checked = definition::CheckPut(client::ReadGraph(located.root), node);
    const std::string text = layout::kShebang + definition::NodeText(checked);
    if (dry_run) {
        std::fputs(text.c_str(), stdout);
        return;
    }
    try {
        client::WriteNode(path, text, create);
    } catch (const std::runtime_error& error) {
        // Checked, yet refused: the graph changed in between.
        throw std::runtime_error(
            std::string(error.what()) +
            "; the graph changed after the check, see the log of empiricd (empiric mount status)"
        );
    }
}

} // namespace mk

inline void EmpiricNodeMk(CLI::App& node) {
    CLI::App* command = node.add_subcommand(
        "mk",
        "make a node file from its op, inputs and attributes, checked as empiricd\n"
        "checks it: a refused node prints why and writes nothing"
    );
    auto file = std::make_shared<std::string>();
    auto op = std::make_shared<std::string>();
    auto inputs = std::make_shared<std::vector<std::string>>();
    auto attrs = std::make_shared<std::vector<std::string>>();
    auto device = std::make_shared<std::string>();
    auto dry_run = std::make_shared<bool>(false);
    command->add_option("node", *file, "the node file to make, such as nodes/z.pbtxt")
        ->type_name("<node>")
        ->required();
    command->add_option("op", *op, "the op of the node, such as AddN")
        ->type_name("<op>")
        ->required();
    command->add_option("-i,--input", *inputs, "an input, in order: x, x:1, ^x for a control input")
        ->type_name("<input>");
    command
        ->add_option(
            "-a,--attr",
            *attrs,
            "an attribute, name=value: T=float, shape='[? 3]', value='[1 2]',\n"
            "or an AttrValue in braces; a type such as T is inferred from the inputs"
        )
        ->type_name("<name=value>");
    command->add_option("-d,--device", *device, "the device of the node")->type_name("<device>");
    command->add_flag("-n,--dry-run", *dry_run, "check the node and print its text, write nothing");
    command->callback([file, op, inputs, attrs, device, dry_run] {
        namespace fs = std::filesystem;
        const fs::path path = fs::absolute(*file).lexically_normal();
        const client::NodeFile located = mk::NodeOf(*file);
        if (fs::exists(path)) {
            throw std::runtime_error(*file + ": the node exists; empiric node set changes it");
        }
        if (!fs::is_directory(path.parent_path())) {
            throw std::runtime_error(
                *file + ": no scope " + fs::path(*file).parent_path().string() +
                "; mkdir -p makes it"
            );
        }
        tensorflow::NodeDef def;
        def.set_name(located.location.name);
        def.set_op(*op);
        for (const std::string& input : *inputs) {
            def.add_input(input);
        }
        def.set_device(*device);
        // An op TensorFlow does not know is refused as a node is, not as
        // a command line.
        const tensorflow::OpDef op_def = attr::OpDefOf(*op);
        tensorflow::DataType guessed = tensorflow::DT_INVALID;
        try {
            guessed = attr::Set(def, op_def, *attrs);
        } catch (const std::invalid_argument& error) {
            throw CLI::ValidationError("--attr", error.what());
        }
        mk::Finish(located, path, def, true, *dry_run);
        if (guessed == tensorflow::DT_INT32) {
            // As Python does, and a trap for a graph of floats.
            std::fprintf(
                stderr,
                "note: %s is int32, guessed from the value; --attr dtype=float makes it float\n",
                located.location.name.c_str()
            );
        }
    });
}

} // namespace empiric
