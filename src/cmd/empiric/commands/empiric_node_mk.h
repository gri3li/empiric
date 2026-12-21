// empiric node mk <node> <op> [-i input]... [--attr name=value]...
// [--device device] [-c line]... [--dry-run] [--mkdir]: makes a node file of a
// mount, of nodes/ or of the body of a function, library/<f>/nodes/, without
// writing its text by hand. The op may be a function of the graph too. It builds the NodeDef, checks it as empiricd does, against
// one version of graph.pbtxt, and prints why it is refused, before it writes
// anything. Then it writes the file, as cp would; --dry-run prints the text
// instead.

#pragma once

#include <CLI/CLI.hpp>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <ranges>
#include <stdexcept>
#include <string>
#include <vector>

#include "attr/attr.h"
#include "client/client.h"
#include "definition/check.h"
#include "definition/text.h"
#include "layout/layout.h"
#include "log/log.h"
#include "tensorflow/core/framework/node_def.pb.h"
#include "tensorflow/core/framework/types.pb.h"

namespace empiric {

// What empiric node mk and ch share; empiric_node_ch.h includes it.
namespace mk {

// The node file `file` and its node, of nodes/ or of the body of a function
// of `graph`. Throws std::runtime_error for a file that is not one, or of a
// function the graph has not.
inline client::NodeFile NodeOf(const std::string& file, const tensorflow::GraphDef& graph) {
    client::NodeFile located = client::Locate(file);
    const std::string& function = located.location.function;
    if (!function.empty()) {
        bool found = false;
        for (const tensorflow::FunctionDef& f : graph.library().function()) {
            found = found || f.signature().name() == function;
        }
        if (!found) {
            throw std::runtime_error(
                file + ": no function " + function + "; mkdir library/" + function + " makes it"
            );
        }
    }
    return located;
}

// The inputs of a node of a body as TensorFlow has them there: mul and mul:1
// as mul:z:0 (attr::BodyInput()). Those of the graph stay.
inline void BodyInputs(
    tensorflow::NodeDef& node,
    const client::NodeFile& located,
    const tensorflow::GraphDef& graph
) {
    if (located.location.function.empty()) {
        return;
    }
    for (std::string& input : *node.mutable_input()) {
        input = attr::BodyInput(graph, located.location.function, input);
    }
}

// The text of `node` checked against `graph`, one version of graph.pbtxt: as
// TensorFlow completes it, as the file reads after (tree/), so --dry-run
// prints what cat will: with the shebang and an empty line in nodes/, as it
// is in a body.
inline std::string Checked(
    const client::NodeFile& located,
    const tensorflow::GraphDef& graph,
    const tensorflow::NodeDef& node
) {
    const std::string& function = located.location.function;
    const tensorflow::NodeDef checked = definition::CheckPut(graph, node, function);
    const std::string text = definition::NodeText(checked);
    return function.empty() ? layout::kShebang + std::string("\n") + text : text;
}

// Adds -c, --comment to `command`, of `what`: "of the node" or such.
inline void
AddComment(CLI::App* command, std::vector<std::string>& lines, const std::string& what) {
    command
        ->add_option(
            "-c,--comment",
            lines,
            "A line of the comment " + what + ", the lines of # at the top of its file"
        )
        ->type_name("<line>")
        // One line a --comment, so that the next argument is not a line; "" as a
        // line too, an empty one.
        ->allow_extra_args(false);
}

// Gives `node` the comment of `lines`, a line each, as --comment gives them.
inline void SetComment(tensorflow::NodeDef& node, const std::vector<std::string>& lines) {
    std::string text = lines.front();
    for (size_t i = 1; i < lines.size(); ++i) {
        text += "\n" + lines[i];
    }
    (*node.mutable_attr())[definition::kComment].set_s(text);
}

// Writes the checked `text` to `path`.
inline void Write(const std::filesystem::path& path, const std::string& text, bool create) {
    try {
        client::WriteNode(path, text, create);
    } catch (const std::runtime_error& error) {
        // Checked, yet refused: the graph changed in between.
        throw std::runtime_error(
            std::string(error.what()) +
            "; the graph changed after the check, see the log of empiricd (empiric mount show)"
        );
    }
}

// Checks `node`, then writes it to `path`, or prints it for `dry_run`.
inline void Finish(
    const client::NodeFile& located,
    const tensorflow::GraphDef& graph,
    const std::filesystem::path& path,
    const tensorflow::NodeDef& node,
    bool create,
    bool dry_run
) {
    const std::string text = Checked(located, graph, node);
    if (dry_run) {
        std::fputs(text.c_str(), stdout);
        return;
    }
    Write(path, text, create);
}

// The directories above `path` that are not there, the deepest first, up to
// nodes/ of the graph or of a body, which NodeOf() tells is there.
inline std::vector<std::filesystem::path> Missing(const std::filesystem::path& path) {
    std::vector<std::filesystem::path> missing;
    for (std::filesystem::path dir = path.parent_path(); !std::filesystem::is_directory(dir);
         dir = dir.parent_path()) {
        missing.push_back(dir);
    }
    return missing;
}

// Makes `dirs`, the deepest first as Missing() gives them, and writes `text`
// to `path`. empiricd removes the NoOps .keep that mkdir made in them: the
// node keeps the scopes. If the write fails, the scopes go again.
inline void WriteInScopes(
    const std::vector<std::filesystem::path>& dirs,
    const std::filesystem::path& path,
    const std::string& text
) {
    namespace fs = std::filesystem;
    std::vector<fs::path> made;
    try {
        for (const fs::path& dir : std::views::reverse(dirs)) {
            fs::create_directory(dir);
            made.push_back(dir);
        }
        Write(path, text, true);
    } catch (...) {
        for (const fs::path& dir : std::views::reverse(made)) {
            std::error_code ignored;
            fs::remove(dir, ignored);
        }
        throw;
    }
}

} // namespace mk

inline CLI::App* EmpiricNodeMk(CLI::App& node) {
    CLI::App* command = node.add_subcommand(
        "mk",
        "Make a node file from its op, inputs and attributes, checked as empiricd checks it"
    );
    auto file = std::make_shared<std::string>();
    auto op = std::make_shared<std::string>();
    auto inputs = std::make_shared<std::vector<std::string>>();
    auto attrs = std::make_shared<std::vector<std::string>>();
    auto device = std::make_shared<std::string>();
    auto comment = std::make_shared<std::vector<std::string>>();
    auto dry_run = std::make_shared<bool>(false);
    auto mkdir = std::make_shared<bool>(false);
    command
        ->add_option(
            "node",
            *file,
            "The node file to make, such as nodes/z.pbtxt or library/f/nodes/z.pbtxt"
        )
        ->type_name("<node>")
        ->required();
    command->add_option("op", *op, "The op of the node, such as AddN, or a function of the graph")
        ->type_name("<op>")
        ->required();
    command
        ->add_option("-i,--input", *inputs, "An input, in order: x, x:1, or ^x for a control input")
        ->type_name("<input>");
    command
        ->add_option(
            "-a,--attr",
            *attrs,
            "An attribute: T=float, shape='[? 3]', value='[1 2]' or an AttrValue in braces; T and "
            "the like are inferred"
        )
        ->type_name("<name=value>");
    command->add_option("-d,--device", *device, "The device of the node")->type_name("<device>");
    mk::AddComment(command, *comment, "of the node");
    command->add_flag("-n,--dry-run", *dry_run, "Check the node and print its text, write nothing");
    command->add_flag(
        "-m,--mkdir",
        *mkdir,
        "Make the scopes of the node that are missing, as mkdir -p"
    );
    command->callback([file, op, inputs, attrs, device, comment, dry_run, mkdir] {
        namespace fs = std::filesystem;
        const fs::path path = fs::absolute(*file).lexically_normal();
        const tensorflow::GraphDef graph = client::ReadGraph(client::Locate(*file).root);
        const client::NodeFile located = mk::NodeOf(*file, graph);
        if (fs::exists(path)) {
            throw std::runtime_error(*file + ": the node exists; empiric node ch changes it");
        }
        const std::vector<fs::path> missing = mk::Missing(path);
        if (!missing.empty() && !*mkdir) {
            throw std::runtime_error(
                *file + ": no scope " + fs::path(*file).parent_path().string() +
                "; --mkdir makes it"
            );
        }
        tensorflow::NodeDef def;
        def.set_name(located.location.name);
        def.set_op(*op);
        for (const std::string& input : *inputs) {
            def.add_input(input);
        }
        def.set_device(*device);
        if (!comment->empty()) {
            mk::SetComment(def, *comment);
        }
        mk::BodyInputs(def, located, graph);
        // An op TensorFlow does not know is refused as a node is, not as
        // a command line.
        const tensorflow::OpDef op_def = attr::OpDefOf(*op, graph);
        tensorflow::DataType guessed = tensorflow::DT_INVALID;
        try {
            guessed = attr::Set(def, op_def, *attrs);
        } catch (const std::invalid_argument& error) {
            throw CLI::ValidationError("--attr", error.what());
        }
        if (!located.location.function.empty()) {
            attr::InferInBody(def, op_def, graph, located.location.function);
        }
        const std::string text = mk::Checked(located, graph, def);
        if (*dry_run) {
            std::fputs(text.c_str(), stdout);
        } else {
            mk::WriteInScopes(missing, path, text);
        }
        if (guessed == tensorflow::DT_INT32) {
            // As Python does, and a trap for a graph of floats.
            log::Note(
                located.location.name +
                " is int32, guessed from the value\nhint: --attr dtype=float makes it float"
            );
        }
    });
    return command;
}

} // namespace empiric
