// empiric node rm [-r] [--dry-run] <node>...: removes node files, as rm does,
// but tells why a node cannot go before it tries: a node that others take as
// an input, or colocate with (_class: "loc:@x"), stays, and the error names
// their files. --recursive removes those too, and theirs, each after the
// nodes that take it. Nothing is removed when one of the nodes cannot go.
// The nodes are of one area: nodes/, or the body of one function, where a
// node in the ret of the function stays as well: no node takes the ret.

#pragma once

#include <CLI/CLI.hpp>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <filesystem>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>

#include "client/client.h"
#include "definition/definition.h"
#include "layout/layout.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric {

// What only empiric node rm uses.
namespace rm {

using Nodes = google::protobuf::RepeatedPtrField<tensorflow::NodeDef>;

// The names of the nodes that refer to each node of `nodes`, as empiricd
// counts them for a removal: an input, a control input, a colocation. In the
// order of the area, each once. An input of `arguments`, in a body, is none.
inline std::map<std::string, std::vector<std::string>>
Users(const Nodes& nodes, const std::set<std::string>& arguments = {}) {
    std::map<std::string, std::vector<std::string>> users;
    for (const tensorflow::NodeDef& node : nodes) {
        users[node.name()];
    }
    for (const tensorflow::NodeDef& node : nodes) {
        std::set<std::string> referred;
        for (const std::string& input : node.input()) {
            if (arguments.contains(input)) {
                continue;
            }
            referred.insert(
                definition::InputNode(input.starts_with('^') ? input.substr(1) : input)
            );
        }
        const auto colocation = node.attr().find("_class");
        if (colocation != node.attr().end()) {
            for (const std::string& value : colocation->second.list().s()) {
                if (value.starts_with("loc:@")) {
                    referred.insert(value.substr(5));
                }
            }
        }
        referred.erase(node.name());
        for (const std::string& name : referred) {
            if (users.contains(name)) {
                users[name].push_back(node.name());
            }
        }
    }
    return users;
}

// The nodes to remove, in an order where each goes after all that refer to
// it: `names`, with --recursive those that refer to them too. Throws
// std::runtime_error for a node that others refer to, without --recursive,
// or that is in a cycle; `path` gives the file of a node to name there.
inline std::vector<std::string> Order(
    const Nodes& nodes,
    const std::set<std::string>& arguments,
    const std::vector<std::string>& names,
    bool recursive,
    const std::function<std::string(const std::string&)>& path
) {
    const auto users = Users(nodes, arguments);
    std::set<std::string> gone(names.begin(), names.end());
    if (recursive) {
        std::vector<std::string> queue(names.begin(), names.end());
        while (!queue.empty()) {
            const std::string name = queue.back();
            queue.pop_back();
            for (const std::string& user : users.at(name)) {
                if (gone.insert(user).second) {
                    queue.push_back(user);
                }
            }
        }
    } else {
        for (const std::string& name : names) {
            std::string kept;
            for (const std::string& user : users.at(name)) {
                if (!gone.contains(user)) {
                    kept += "\n  " + path(user);
                }
            }
            if (!kept.empty()) {
                throw std::runtime_error(
                    path(name) + ": an input of other nodes, which stay:" + kept +
                    "\nhint: --recursive removes them too; empiric node ch changes their inputs"
                );
            }
        }
    }
    // Leaves first: a node goes once none that refers to it is left.
    std::vector<std::string> order;
    std::set<std::string> left = gone;
    while (!left.empty()) {
        std::vector<std::string> ready;
        for (const std::string& name : left) {
            bool used = false;
            for (const std::string& user : users.at(name)) {
                used = used || left.contains(user);
            }
            if (!used) {
                ready.push_back(name);
            }
        }
        if (ready.empty()) {
            throw std::runtime_error(
                "the nodes refer to each other in a cycle, such as " + *left.begin() +
                ": no order removes them one by one"
            );
        }
        for (const std::string& name : ready) {
            order.push_back(name);
            left.erase(name);
        }
    }
    return order;
}

// Removes the nodes `names` of the area of `function`, "" for nodes/, of the
// mount at `root`, as empiric node rm does: checked first against one version
// of graph.pbtxt, then one unlink each, in Order(). `files` are the files as
// the user named them, for the errors; `relative` prints paths relative to
// the current directory. With `dry_run`, prints the files instead.
inline void Remove(
    const std::filesystem::path& root,
    const std::string& function,
    const std::vector<std::string>& names,
    const std::vector<std::string>& files,
    bool recursive,
    bool dry_run,
    bool relative
) {
    namespace fs = std::filesystem;
    const tensorflow::GraphDef def = client::ReadGraph(root);
    const Nodes* nodes = &def.node();
    const tensorflow::FunctionDef* body = nullptr;
    std::set<std::string> arguments;
    if (!function.empty()) {
        for (const tensorflow::FunctionDef& f : def.library().function()) {
            if (f.signature().name() == function) {
                body = &f;
            }
        }
        if (!body) {
            throw std::runtime_error(files.front() + ": no function " + function);
        }
        nodes = &body->node_def();
        for (const auto& arg : body->signature().input_arg()) {
            arguments.insert(arg.name());
        }
    }
    std::set<std::string> known;
    for (const tensorflow::NodeDef& node : *nodes) {
        known.insert(node.name());
    }
    for (size_t i = 0; i < names.size(); ++i) {
        if (!known.contains(names[i])) {
            throw std::runtime_error(files[i] + ": no such node in the graph");
        }
    }
    const auto display = [&](const std::string& name) {
        return client::Display(root / layout::NodePath(function, name), relative);
    };
    const std::vector<std::string> order = Order(*nodes, arguments, names, recursive, display);
    if (body) {
        // The ret is no node: --recursive cannot remove what takes them there.
        std::set<std::string> returned;
        for (const auto& [key, value] : body->ret()) {
            if (!arguments.contains(value)) {
                returned.insert(definition::InputNode(value));
            }
        }
        for (const auto& [key, value] : body->control_ret()) {
            returned.insert(value);
        }
        for (const std::string& name : order) {
            if (returned.contains(name)) {
                throw std::runtime_error(
                    display(name) + ": in the ret of the function " + function +
                    ", which stays\nhint: the ret is in " +
                    client::Display(root / "library" / function / layout::kFunctionFile, relative)
                );
            }
        }
    }
    for (const std::string& name : order) {
        const fs::path path = root / layout::NodePath(function, name);
        if (dry_run) {
            std::printf("%s\n", client::Display(path, relative).c_str());
            continue;
        }
        if (::unlink(path.c_str()) != 0) {
            // Checked, yet refused: the graph changed in between.
            throw std::runtime_error(
                client::Display(path, relative) + ": " + std::strerror(errno) +
                "; the graph changed after the check, see the log of empiricd " +
                "(empiric mount show)"
            );
        }
    }
}

} // namespace rm

inline CLI::App* EmpiricNodeRm(CLI::App& node) {
    CLI::App* command = node.add_subcommand(
        "rm",
        "Remove node files, or say which nodes still take them as inputs"
    );
    // The values live as long as the command: its callback holds them.
    auto files = std::make_shared<std::vector<std::string>>();
    auto recursive = std::make_shared<bool>(false);
    auto dry_run = std::make_shared<bool>(false);
    command->add_flag(
        "-r,--recursive",
        *recursive,
        "Remove the nodes that take one as an input too, and theirs"
    );
    command->add_flag("-n,--dry-run", *dry_run, "Print the files it would remove, remove nothing");
    command
        ->add_option("node", *files, "A node file of nodes/, or of library/<f>/nodes/, of a mount")
        ->type_name("<node>")
        ->required();
    command->callback([files, recursive, dry_run] {
        namespace fs = std::filesystem;
        fs::path root;
        std::string function;
        bool relative = true;
        std::vector<std::string> names;
        for (const std::string& file : *files) {
            const client::NodeFile node = client::Locate(file);
            if (!root.empty() && node.root != root) {
                throw std::runtime_error(file + ": of another mount");
            }
            if (!names.empty() && node.location.function != function) {
                throw std::runtime_error(
                    file + ": of another area: the nodes are of nodes/ or of one function"
                );
            }
            root = node.root;
            function = node.location.function;
            relative = relative && fs::path(file).is_relative();
            names.push_back(node.location.name);
        }
        rm::Remove(root, function, names, *files, *recursive, *dry_run, relative);
    });
    return command;
}

} // namespace empiric
