// empiric fn rm [-r] [--dry-run] <function>...: removes functions with their
// bodies, which rm -r of their directories cannot do: the nodes of a body go
// in an order where each goes after those that take it, and a node in the
// ret goes once the outputs are dropped. A function that a node calls stays,
// and the error names their files; --recursive removes those too, as empiric
// node rm -r does. A gradient of the library is changed in graph.pbtxt only.
// --dry-run prints the files that would go, in order.

#pragma once

#include <CLI/CLI.hpp>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>

#include "client/client.h"
#include "cmd/empiric/components/node_order_builder.h"
#include "cmd/empiric/components/node_remover.h"
#include "definition/edit.h"
#include "empiric_fn.h"
#include "layout/layout.h"

namespace empiric {

// What only empiric fn rm uses.
namespace fn_rm {

// Fails with the errno of a step that the check let through.
[[noreturn]] inline void Changed(const std::string& what) {
    throw std::runtime_error(
        what + ": " + std::strerror(errno) +
        "; the graph changed after the check, see the log of empiricd (empiric mount show)"
    );
}

// Removes the function `function` of the mount at `root`: with `recursive`,
// what calls it first, area by area, as node rm -r; then its outputs, so its
// ret names no node; then its body, leaves first; then its directory.
inline void Remove(
    const NodeOrderBuilder& builder,
    const NodeRemover& remover,
    const std::filesystem::path& root,
    const std::string& given,
    const std::string& function,
    bool recursive,
    bool dry_run,
    bool relative
) {
    namespace fs = std::filesystem;
    tensorflow::GraphDef def = client::ReadGraph(root);
    fn::Get(def, function, given);
    // What calls it, by area: "" for nodes/.
    std::map<std::string, std::vector<std::string>> callers;
    std::string files;
    for (const std::string& caller : definition::Callers(def, function)) {
        if (caller.starts_with("gradient of ")) {
            throw std::runtime_error(
                given + ": the " + caller + ", in graph.pbtxt, which a file does not change"
            );
        }
        const size_t colon = caller.find(':');
        const std::string area = colon == std::string::npos ? "" : caller.substr(0, colon);
        if (area == function) {
            continue; // it calls itself: it goes with its body
        }
        callers[area].push_back(colon == std::string::npos ? caller : caller.substr(colon + 1));
        files += "\n  " + fn::CallerFile(root, caller, relative);
    }
    if (!callers.empty() && !recursive) {
        throw std::runtime_error(
            given + ": called by nodes, which stay:" + files +
            "\nhint: --recursive removes them too"
        );
    }
    for (const auto& [area, names] : callers) {
        std::vector<std::string> named;
        for (const std::string& name : names) {
            named.push_back(client::Display(root / layout::NodePath(area, name), relative));
        }
        remover.Remove(root, area, names, named, relative, {.recursive = true, .dry_run = dry_run});
    }
    const fs::path dir = root / layout::FunctionPath(function);
    if (!dry_run) {
        def = client::ReadGraph(root);
    }
    const tensorflow::FunctionDef& body = fn::Get(def, function, given);
    if (body.node_def_size() > 0) {
        // No output, no ret: then no node of the body is held by it.
        if (!dry_run && body.signature().output_arg_size() > 0) {
            tensorflow::FunctionDef bare = body;
            bare.mutable_signature()->clear_output_arg();
            bare.clear_ret();
            bare.clear_control_ret();
            bare.clear_node_def();
            fn::Write(root, bare);
        }
        std::set<std::string> arguments;
        for (const auto& arg : body.signature().input_arg()) {
            arguments.insert(arg.name());
        }
        std::vector<std::string> names;
        for (const tensorflow::NodeDef& node : body.node_def()) {
            names.push_back(node.name());
        }
        const auto display = [&](const std::string& name) {
            return client::Display(root / layout::NodePath(function, name), relative);
        };
        for (const std::string& name :
             builder.Build(body.node_def(), arguments, names, true, display)) {
            const fs::path path = root / layout::NodePath(function, name);
            if (dry_run) {
                std::printf("%s\n", display(name).c_str());
            } else if (::unlink(path.c_str()) != 0) {
                Changed(display(name));
            }
        }
    }
    if (dry_run) {
        std::printf("%s/\n", client::Display(dir, relative).c_str());
    } else if (::rmdir(dir.c_str()) != 0) {
        Changed(client::Display(dir, relative));
    }
}

} // namespace fn_rm

inline CLI::App* EmpiricFnRm(CLI::App& group) {
    CLI::App* command = group.add_subcommand(
        "rm",
        "Remove functions with their bodies, or say which nodes still call them"
    );
    auto names = std::make_shared<std::vector<std::string>>();
    auto recursive = std::make_shared<bool>(false);
    auto dry_run = std::make_shared<bool>(false);
    command
        ->add_flag("-r,--recursive", *recursive, "Remove the nodes that call one too, and theirs");
    command->add_flag("-n,--dry-run", *dry_run, "Print the files it would remove, remove nothing");
    command->add_option("function", *names, "A function, such as SquareOf or library/SquareOf")
        ->type_name("<function>")
        ->required();
    command->callback([names, recursive, dry_run] {
        const NodeOrderBuilder builder;
        const NodeRemover remover(builder);

        for (const std::string& name : *names) {
            const client::NodeFile located = client::LocateFunction(name);
            const bool relative = std::filesystem::path(name).is_relative();
            fn_rm::Remove(
                builder,
                remover,
                located.root,
                name,
                located.location.function,
                *recursive,
                *dry_run,
                relative
            );
        }
    });
    return command;
}

} // namespace empiric
