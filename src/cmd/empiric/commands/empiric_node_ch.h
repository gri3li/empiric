// empiric node ch <node> [-i n=input]... [--add-input input]...
// [--rm-input n]... [--attr name=value]... [--rm-attr name]...
// [--device device] [-c line... | --rm-comment] [--dry-run]: changes some fields of a node file and
// leaves the rest, checked as empiric node mk checks a new node: a refused
// change prints why and writes nothing. A node of nodes/ or of the body of a
// function, library/<f>/nodes/, whose inputs are written as node mk reads
// them there.

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <charconv>
#include <cstdio>
#include <filesystem>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <vector>

#include "attr/attr.h"
#include "client/client.h"
#include "cmd/empiric/components/node_comment_option.h"
#include "cmd/empiric/components/node_editor.h"
#include "cmd/empiric/components/node_reader.h"
#include "cmd/empiric/components/node_writer.h"
#include "definition/text.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric {

// What only empiric node ch uses.
namespace ch {

// An index of an input of `node`: 0 is the first. Throws CLI::ValidationError.
inline int
IndexOf(const std::string& option, const std::string& text, const tensorflow::NodeDef& node) {
    int index = -1;
    const char* end = text.data() + text.size();
    const auto [rest, error] = std::from_chars(text.data(), end, index);
    if (error != std::errc() || rest != end || index < 0) {
        throw CLI::ValidationError(option, text + ": not an index of an input, 0 is the first");
    }
    if (index >= node.input_size()) {
        throw CLI::ValidationError(
            option,
            text + ": " + node.name() + " has " + std::to_string(node.input_size()) +
                " inputs, 0 to " + std::to_string(node.input_size() - 1)
        );
    }
    return index;
}

// `node` with the changes of the command line: the inputs replaced by the
// indexes they had, then removed, then added; the attributes after. A change
// of the inputs drops the attributes TensorFlow infers from them, such as T,
// unless --attr gives them.
inline void Change(
    tensorflow::NodeDef& node,
    const tensorflow::OpDef& def,
    const std::vector<std::string>& replaced,
    const std::vector<std::string>& added,
    const std::vector<std::string>& removed,
    const std::vector<std::string>& attrs,
    const std::vector<std::string>& dropped
) {
    for (const std::string& pair : replaced) {
        const size_t eq = pair.find('=');
        if (eq == std::string::npos) {
            throw CLI::ValidationError("--input", pair + ": not n=input, such as 1=z");
        }
        const int index = IndexOf("--input", pair.substr(0, eq), node);
        node.set_input(index, pair.substr(eq + 1));
    }
    std::set<int, std::greater<>> gone;
    for (const std::string& text : removed) {
        gone.insert(IndexOf("--rm-input", text, node));
    }
    for (const int index : gone) {
        node.mutable_input()->erase(node.mutable_input()->begin() + index);
    }
    for (const std::string& input : added) {
        node.add_input(input);
    }
    if (!replaced.empty() || !removed.empty() || !added.empty()) {
        std::set<std::string> given;
        for (const std::string& pair : attrs) {
            given.insert(pair.substr(0, pair.find('=')));
        }
        for (const std::string& name : attr::Inferred(def)) {
            if (!given.contains(name)) {
                node.mutable_attr()->erase(name);
            }
        }
    }
    for (const std::string& name : dropped) {
        if (!node.attr().contains(name)) {
            std::string message = name + ": " + node.name();
            message += " has no attribute " + name;
            throw CLI::ValidationError("--rm-attr", message);
        }
        node.mutable_attr()->erase(name);
    }
    try {
        attr::Set(node, def, attrs);
    } catch (const std::invalid_argument& error) {
        throw CLI::ValidationError("--attr", error.what());
    }
}

} // namespace ch

inline CLI::App* EmpiricNodeCh(CLI::App& node) {
    CLI::App* command = node.add_subcommand(
        "ch",
        "Change fields of a node file and keep the rest, checked as empiricd checks it"
    );
    auto file = std::make_shared<std::string>();
    auto replaced = std::make_shared<std::vector<std::string>>();
    auto added = std::make_shared<std::vector<std::string>>();
    auto removed = std::make_shared<std::vector<std::string>>();
    auto attrs = std::make_shared<std::vector<std::string>>();
    auto dropped = std::make_shared<std::vector<std::string>>();
    auto device = std::make_shared<std::string>();
    auto comment = std::make_shared<std::vector<std::string>>();
    auto uncomment = std::make_shared<bool>(false);
    auto dry_run = std::make_shared<bool>(false);
    command->add_option("node", *file, "The node file to change, such as nodes/y.pbtxt")
        ->type_name("<node>")
        ->required();
    command->add_option("-i,--input", *replaced, "Replace the input n, 0 the first: 1=z")
        ->type_name("<n=input>");
    command->add_option("--add-input", *added, "Add an input at the end: x, x:1 or ^x")
        ->type_name("<input>");
    command->add_option("--rm-input", *removed, "Remove the input n, 0 the first")
        ->type_name("<n>");
    command
        ->add_option(
            "-a,--attr",
            *attrs,
            "Set an attribute, as node mk reads it; a change of the inputs infers T and the like "
            "anew"
        )
        ->type_name("<name=value>");
    command->add_option("--rm-attr", *dropped, "Remove an attribute, back to its default")
        ->type_name("<name>");
    CLI::Option* device_option =
        command->add_option("-d,--device", *device, "The device of the node, '' for none")
            ->type_name("<device>");
    const NodeCommentOption comment_option;
    comment_option.AddTo(command, *comment, "in place of the one of the node");
    command->add_flag("--rm-comment", *uncomment, "Remove the comment of the node");
    command
        ->add_flag("-n,--dry-run", *dry_run, "Check the change and print the node, write nothing");
    command->callback([=] {
        const NodeReader reader;
        const NodeEditor editor;
        const NodeWriter writer;

        namespace fs = std::filesystem;
        // Here, not by excludes(), which --help would print.
        if (!comment->empty() && *uncomment) {
            throw CLI::ValidationError("--comment and --rm-comment: one or the other");
        }
        const fs::path path = fs::absolute(*file).lexically_normal();
        const tensorflow::GraphDef graph = client::ReadGraph(client::Locate(*file).root);
        const client::NodeFile located = reader.Locate(*file, graph);
        if (!fs::exists(path)) {
            throw std::runtime_error(*file + ": no node; empiric node mk makes it");
        }
        tensorflow::NodeDef def =
            definition::ParseNode(client::ReadFile(path.parent_path(), path.filename().string()));
        def.set_name(located.location.name); // the path is the name
        const tensorflow::OpDef op_def = attr::OpDefOf(def.op(), graph);
        ch::Change(def, op_def, *replaced, *added, *removed, *attrs, *dropped);
        editor.ResolveBodyInputs(def, located, graph);
        if (!located.location.function.empty()) {
            attr::InferInBody(def, op_def, graph, located.location.function);
        }
        if (device_option->count() > 0) {
            def.set_device(*device);
        }
        if (!comment->empty()) {
            editor.SetComment(def, *comment);
        } else if (*uncomment) {
            if (def.mutable_attr()->erase(definition::kComment) == 0) {
                throw CLI::ValidationError("--rm-comment", def.name() + " has no comment");
            }
        }
        const std::string text = writer.Text(located, graph, def);
        if (*dry_run) {
            std::fputs(text.c_str(), stdout);
        } else {
            writer.Write(path, text, false);
        }
    });
    return command;
}

} // namespace empiric
