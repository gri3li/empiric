// empiric node mk <node> <op> [-i input]... [--attr name=value]...
// [--device device] [--dry-run] [--mkdir]: makes a node file of a mount without writing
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

// The text of `node` checked against one version of graph.pbtxt: as
// TensorFlow completes it, with the shebang.
inline std::string Checked(const client::NodeFile& located, const tensorflow::NodeDef& node) {
    const tensorflow::NodeDef checked = definition::CheckPut(client::ReadGraph(located.root), node);
    return layout::kShebang + definition::NodeText(checked);
}

// Writes the checked `text` to `path`.
inline void Write(const std::filesystem::path& path, const std::string& text, bool create) {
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

// Checks `node`, then writes it to `path`, or prints it for `dry_run`.
inline void Finish(
    const client::NodeFile& located,
    const std::filesystem::path& path,
    const tensorflow::NodeDef& node,
    bool create,
    bool dry_run
) {
    const std::string text = Checked(located, node);
    if (dry_run) {
        std::fputs(text.c_str(), stdout);
        return;
    }
    Write(path, text, create);
}

// The directories above `path` that are not there, the deepest first, up to
// nodes/.
inline std::vector<std::filesystem::path> Missing(const std::filesystem::path& path) {
    std::vector<std::filesystem::path> missing;
    for (std::filesystem::path dir = path.parent_path(); !std::filesystem::is_directory(dir);
         dir = dir.parent_path()) {
        missing.push_back(dir);
    }
    return missing;
}

// Makes `dirs`, the deepest first as Missing() gives them, writes `text` to
// `path`, then removes the NoOps .keep that mkdir made in them: the node keeps
// the scopes. If the write fails, the scopes go again.
inline void WriteInScopes(
    const std::vector<std::filesystem::path>& dirs,
    const std::filesystem::path& path,
    const std::string& text
) {
    namespace fs = std::filesystem;
    const auto keep = [](const fs::path& dir) {
        return dir / layout::NodeFile(layout::kKeep);
    };
    std::vector<fs::path> made;
    try {
        for (auto it = dirs.rbegin(); it != dirs.rend(); ++it) {
            fs::create_directory(*it);
            made.push_back(*it);
        }
        Write(path, text, true);
    } catch (...) {
        for (auto it = made.rbegin(); it != made.rend(); ++it) {
            std::error_code ignored;
            fs::remove(keep(*it), ignored);
        }
        throw;
    }
    for (auto it = made.rbegin(); it != made.rend(); ++it) {
        std::error_code ignored;
        fs::remove(keep(*it), ignored);
    }
}

} // namespace mk

inline CLI::App* EmpiricNodeMk(CLI::App& node) {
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
    auto mkdir = std::make_shared<bool>(false);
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
    command->add_flag(
        "-m,--mkdir",
        *mkdir,
        "make the scopes of the node that are not there, as mkdir -p"
    );
    command->callback([file, op, inputs, attrs, device, dry_run, mkdir] {
        namespace fs = std::filesystem;
        const fs::path path = fs::absolute(*file).lexically_normal();
        const client::NodeFile located = mk::NodeOf(*file);
        if (fs::exists(path)) {
            throw std::runtime_error(*file + ": the node exists; empiric node set changes it");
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
        // An op TensorFlow does not know is refused as a node is, not as
        // a command line.
        const tensorflow::OpDef op_def = attr::OpDefOf(*op);
        tensorflow::DataType guessed = tensorflow::DT_INVALID;
        try {
            guessed = attr::Set(def, op_def, *attrs);
        } catch (const std::invalid_argument& error) {
            throw CLI::ValidationError("--attr", error.what());
        }
        const std::string text = mk::Checked(located, def);
        if (*dry_run) {
            std::fputs(text.c_str(), stdout);
        } else {
            mk::WriteInScopes(missing, path, text);
        }
        if (guessed == tensorflow::DT_INT32) {
            // As Python does, and a trap for a graph of floats.
            std::fprintf(
                stderr,
                "note: %s is int32, guessed from the value; --attr dtype=float makes it float\n",
                located.location.name.c_str()
            );
        }
    });
    return command;
}

} // namespace empiric
