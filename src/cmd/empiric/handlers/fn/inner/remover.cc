#include "cmd/empiric/handlers/fn/inner/remover.h"

#include <cerrno>
#include <cstdio>
#include <cstring>
#include <map>
#include <set>
#include <stdexcept>
#include <unistd.h>
#include <vector>

#include "inner/definition/function_editor.h"
#include "inner/layout/location.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

    void Remover::Remove(const std::string& path, const Settings& settings) const {
        const inner::client::NodeFile located = locator_.LocateFunction(path);
        const bool relative = std::filesystem::path(path).is_relative();
        Remove(located.root, path, located.location.function, relative, settings);
    }

    void Remover::Remove(
        const std::filesystem::path& root,
        const std::string& given,
        const std::string& function,
        bool relative,
        const Settings& settings
    ) const {
        namespace fs = std::filesystem;
        tensorflow::GraphDef def = mount_reader_.ReadGraph(root);
        reader_.Get(def, function, given);
        // What calls it, by area: "" for nodes/.
        std::map<std::string, std::vector<std::string>> callers;
        std::string files;
        for (const std::string& caller : function_editor_.Callers(def, function)) {
            if (caller.starts_with("gradient of ")) {
                std::string message = given;
                message += ": the " + caller;
                message += ", in the graph file, which no file of the mount changes";
                throw std::runtime_error(message);
            }
            const size_t colon = caller.find(':');
            const std::string area = colon == std::string::npos ? "" : caller.substr(0, colon);
            if (area == function) {
                continue; // it calls itself: it goes with its body
            }
            callers[area].push_back(colon == std::string::npos ? caller : caller.substr(colon + 1));
            files += "\n  " + reader_.CallerFile(root, caller, relative);
        }
        if (!callers.empty() && !settings.recursive) {
            throw std::runtime_error(
                given + ": called by nodes, which stay:" + files +
                "\nhint: --recursive removes them too"
            );
        }
        for (const auto& [area, names] : callers) {
            std::vector<std::string> named;
            for (const std::string& name : names) {
                named.push_back(paths_.Format(
                    root / ::empiric::inner::layout::Location::NodePath(area, name),
                    relative
                ));
            }
            nodes_.Remove(
                root,
                area,
                names,
                named,
                relative,
                {.recursive = true, .dry_run = settings.dry_run}
            );
        }
        const fs::path dir = root / ::empiric::inner::layout::Location::FunctionPath(function);
        if (!settings.dry_run) {
            def = mount_reader_.ReadGraph(root);
        }
        const tensorflow::FunctionDef& body = reader_.Get(def, function, given);
        if (body.node_def_size() > 0) {
            // No output, no ret: then no node of the body is held by it.
            if (!settings.dry_run && body.signature().output_arg_size() > 0) {
                tensorflow::FunctionDef bare = body;
                bare.mutable_signature()->clear_output_arg();
                bare.clear_ret();
                bare.clear_control_ret();
                bare.clear_node_def();
                writer_.Write(root, bare);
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
                return paths_.Format(
                    root / ::empiric::inner::layout::Location::NodePath(function, name),
                    relative
                );
            };
            for (const std::string& name :
                 builder_.Build(body.node_def(), arguments, names, true, display)) {
                const fs::path path = root /
                    ::empiric::inner::layout::Location::NodePath(function, name);
                if (settings.dry_run) {
                    std::printf("%s\n", display(name).c_str());
                } else if (::unlink(path.c_str()) != 0) {
                    Changed(display(name));
                }
            }
        }
        if (settings.dry_run) {
            std::printf("%s/\n", paths_.Format(dir, relative).c_str());
        } else if (::rmdir(dir.c_str()) != 0) {
            Changed(paths_.Format(dir, relative));
        }
    }

    void Remover::Changed(const std::string& what) {
        throw std::runtime_error(
            what + ": " + std::strerror(errno) +
            "; the graph changed after the check, see the log of empiricd (empiric mount show)"
        );
    }

}
