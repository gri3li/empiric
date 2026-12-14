// empiric inputs [-r] <node>...: the files of the inputs of a node, such as
// nodes/y.pbtxt, one per line, so that `cat $(empiric inputs nodes/y.pbtxt)`
// works. -r gives the inputs of the inputs too. It reads the files of the
// mount only.

#pragma once

#include <CLI/CLI.hpp>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <memory>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "client/client.h"
#include "definition/definition.h"
#include "definition/text.h"
#include "layout/layout.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric {

// What only empiric inputs uses.
namespace inputs {

namespace fs = std::filesystem;

// The node in `file`, read as empiricd reads it (definition/text.h).
inline tensorflow::NodeDef ReadNode(const fs::path& file) {
    const std::ifstream in(file);
    std::stringstream text;
    text << in.rdbuf();
    if (!in) {
        throw std::runtime_error(file.string() + ": cannot read the node");
    }
    try {
        return definition::ParseNode(text.str());
    } catch (const std::invalid_argument& error) {
        throw std::runtime_error(file.string() + ": " + error.what());
    }
}

// The paths of the inputs of the node in `file`, absolute, in their order,
// each once.
inline std::vector<fs::path> Inputs(const fs::path& file) {
    const client::NodeFile node = client::Locate(file);
    const bool in_function = !node.location.function.empty();
    std::vector<fs::path> paths;
    std::set<std::string> seen;
    const tensorflow::NodeDef def = ReadNode(file);
    for (const std::string& input : def.input()) {
        if (in_function && empiric::definition::IsArgument(input)) {
            continue;
        }
        const std::string path =
            layout::NodePath(node.location.function, empiric::definition::InputNode(input));
        if (seen.insert(path).second) {
            paths.push_back(node.root / path);
        }
    }
    return paths;
}

// As the user named the node: relative paths stay relative to here.
inline std::string Show(const fs::path& path, bool relative) {
    return relative ? path.lexically_relative(fs::current_path()).string() : path.string();
}

} // namespace inputs

inline void EmpiricInputs(CLI::App& empiric) {
    CLI::App* command = empiric.add_subcommand(
        "inputs",
        "the files of the inputs of a node, such as nodes/y.pbtxt, one per line;\n"
        "an argument of a function has no file and is left out"
    );
    // The values live as long as the command: its callback holds them.
    auto recursive = std::make_shared<bool>(false);
    auto files = std::make_shared<std::vector<std::string>>();
    command->add_flag("-r,--recursive", *recursive, "the inputs of the inputs too, each once");
    command->add_option("node", *files, "a node file of a mount")->type_name("<node>")->required();
    command->callback([recursive, files] {
        namespace fs = std::filesystem;
        std::set<fs::path> printed;
        for (const std::string& file : *files) {
            const bool relative = fs::path(file).is_relative();
            std::deque<fs::path> queue = {fs::absolute(file).lexically_normal()};
            bool first = true;
            while (!queue.empty()) {
                const fs::path node = queue.front();
                queue.pop_front();
                if (!first && !printed.insert(node).second) {
                    continue;
                }
                if (!first) {
                    std::printf("%s\n", inputs::Show(node, relative).c_str());
                }
                if (first || *recursive) {
                    for (const fs::path& input : inputs::Inputs(node)) {
                        queue.push_back(input);
                    }
                }
                first = false;
            }
        }
    });
}

} // namespace empiric
