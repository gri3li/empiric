// empiric node rm [-r] [--dry-run] <node>...: removes node files, as rm does,
// but tells why a node cannot go before it tries: a node that others take as
// an input, or colocate with (_class: "loc:@x"), stays, and the error names
// their files. --recursive removes those too, and theirs, each after the
// nodes that take it. Nothing is removed when one of the nodes cannot go.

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

// The names of the nodes that refer to each node, as empiricd counts them
// for a removal: an input, a control input, a colocation. In the order of the
// graph, each once.
inline std::map<std::string, std::vector<std::string>> Users(const tensorflow::GraphDef& def) {
    std::map<std::string, std::vector<std::string>> users;
    for (const tensorflow::NodeDef& node : def.node()) {
        users[node.name()];
    }
    for (const tensorflow::NodeDef& node : def.node()) {
        std::set<std::string> referred;
        for (const std::string& input : node.input()) {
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
    const tensorflow::GraphDef& def,
    const std::vector<std::string>& names,
    bool recursive,
    const std::function<std::string(const std::string&)>& path
) {
    const auto users = Users(def);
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
                    "\nhint: -r removes them too; empiric node set changes their inputs"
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

} // namespace rm

inline CLI::App* EmpiricNodeRm(CLI::App& node) {
    CLI::App* command = node.add_subcommand(
        "rm",
        "remove node files, or say why not: the nodes that take one as an input\n"
        "stay, and -r removes them too"
    );
    // The values live as long as the command: its callback holds them.
    auto files = std::make_shared<std::vector<std::string>>();
    auto recursive = std::make_shared<bool>(false);
    auto dry_run = std::make_shared<bool>(false);
    command->add_flag(
        "-r,--recursive",
        *recursive,
        "remove the nodes that take one as an input too, and theirs"
    );
    command->add_flag("-n,--dry-run", *dry_run, "print the files it would remove, remove nothing");
    command->add_option("node", *files, "a node file of nodes/ of a mount")
        ->type_name("<node>")
        ->required();
    command->callback([files, recursive, dry_run] {
        namespace fs = std::filesystem;
        fs::path root;
        bool relative = true;
        std::vector<std::string> names;
        for (const std::string& file : *files) {
            const client::NodeFile node = client::Locate(file);
            if (!node.location.function.empty()) {
                throw std::runtime_error(
                    file + ": a node of a function; only nodes/ is changed here"
                );
            }
            if (!root.empty() && node.root != root) {
                throw std::runtime_error(file + ": of another mount");
            }
            root = node.root;
            relative = relative && fs::path(file).is_relative();
            names.push_back(node.location.name);
        }
        const tensorflow::GraphDef def = client::ReadGraph(root);
        std::set<std::string> known;
        for (const tensorflow::NodeDef& node : def.node()) {
            known.insert(node.name());
        }
        for (size_t i = 0; i < names.size(); ++i) {
            if (!known.contains(names[i])) {
                throw std::runtime_error((*files)[i] + ": no such node in the graph");
            }
        }
        const auto display = [&](const std::string& name) {
            return client::Display(root / layout::NodePath("", name), relative);
        };
        for (const std::string& name : rm::Order(def, names, *recursive, display)) {
            const fs::path path = root / layout::NodePath("", name);
            if (*dry_run) {
                std::printf("%s\n", client::Display(path, relative).c_str());
                continue;
            }
            if (::unlink(path.c_str()) != 0) {
                // Checked, yet refused: the graph changed in between.
                throw std::runtime_error(
                    client::Display(path, relative) + ": " + std::strerror(errno) +
                    "; the graph changed after the check, see the log of empiricd " +
                    "(empiric mount status)"
                );
            }
        }
    });
    return command;
}

} // namespace empiric
