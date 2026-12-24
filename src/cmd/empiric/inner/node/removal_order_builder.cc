#include "cmd/empiric/inner/node/removal_order_builder.h"

#include <stdexcept>

#include "inner/definition/input.h"

namespace empiric::cmd::empiric::inner::node {

    std::vector<std::string> RemovalOrderBuilder::Build(
        const Nodes& nodes,
        const std::set<std::string>& arguments,
        const std::vector<std::string>& names,
        bool recursive,
        const Path& path
    ) const {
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

    std::map<std::string, std::vector<std::string>> RemovalOrderBuilder::Users(
        const RemovalOrderBuilder::Nodes& nodes,
        const std::set<std::string>& arguments
    ) {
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
                    ::empiric::inner::definition::Input::Node(
                        input.starts_with('^') ? input.substr(1) : input
                    )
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

}
