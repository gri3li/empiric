#include "cmd/empiric/inner/node/remover.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <set>
#include <stdexcept>
#include <unistd.h>

#include "inner/definition/input.h"
#include "inner/layout/location.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::inner::node {

    void Remover::Remove(const std::vector<std::string>& files, const Settings& settings) const {
        namespace fs = std::filesystem;
        fs::path root;
        std::string function;
        bool relative = true;
        std::vector<std::string> names;
        for (const std::string& file : files) {
            const inner::client::NodeFile node = locator_.Locate(file);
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
        Remove(root, function, names, files, relative, settings);
    }

    void Remover::Remove(
        const std::filesystem::path& root,
        const std::string& function,
        const std::vector<std::string>& names,
        const std::vector<std::string>& files,
        bool relative,
        const Settings& settings
    ) const {
        namespace fs = std::filesystem;
        const tensorflow::GraphDef def = mount_reader_.ReadGraph(root);
        const RemovalOrderBuilder::Nodes* nodes = &def.node();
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
            return paths_.Format(
                root / ::empiric::inner::layout::Location::NodePath(function, name),
                relative
            );
        };
        const std::vector<std::string> order =
            builder_.Build(*nodes, arguments, names, settings.recursive, display);
        if (body) {
            // The ret is no node: --recursive cannot remove what takes them there.
            std::set<std::string> returned;
            for (const auto& [key, value] : body->ret()) {
                if (!arguments.contains(value)) {
                    returned.insert(::empiric::inner::definition::Input::Node(value));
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
                        paths_.Format(
                            root / "library" / function /
                                ::empiric::inner::layout::Location::kFunctionFile,
                            relative
                        )
                    );
                }
            }
        }
        for (const std::string& name : order) {
            const fs::path path = root /
                ::empiric::inner::layout::Location::NodePath(function, name);
            if (settings.dry_run) {
                std::printf("%s\n", paths_.Format(path, relative).c_str());
                continue;
            }
            if (::unlink(path.c_str()) != 0) {
                // Checked, yet refused: the graph changed in between.
                throw std::runtime_error(
                    paths_.Format(path, relative) + ": " + std::strerror(errno) +
                    "; the graph changed after the check, see the log of empiricd " +
                    "(empiric mount show)"
                );
            }
        }
    }

}
