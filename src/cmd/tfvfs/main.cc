// tfvfs: the client of a mount of tfvfsd, for what files alone do not give.
//
//   tfvfs inputs [-r] <node>...
//
// prints the paths of the nodes that are inputs of <node>, a file such as
// nodes/y.pbtxt, one per line: `cat $(tfvfs inputs nodes/y.pbtxt)`. -r gives
// the inputs of the inputs too. It reads the files of the mount only.

#include <CLI/CLI.hpp>
#include <cstdio>
#include <deque>
#include <filesystem>
#include <fstream>
#include <set>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

#include "google/protobuf/text_format.h"
#include "graph/graph.h"
#include "layout/layout.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace {

namespace fs = std::filesystem;
namespace layout = tfvfs::layout;

// A node file of a mount: the root of the mount, and where in it the node is.
struct NodeFile {
    fs::path root;
    layout::Location location;
};

bool IsRoot(const fs::path& dir) {
    std::error_code error;
    return fs::is_regular_file(dir / "graph.pbtxt", error) &&
        fs::is_directory(dir / "nodes", error);
}

// Finds the root of the mount above `file`: the directory with graph.pbtxt
// and nodes/.
NodeFile Locate(const fs::path& file) {
    const fs::path absolute = fs::absolute(file).lexically_normal();
    for (fs::path dir = absolute.parent_path(); dir != dir.parent_path(); dir = dir.parent_path()) {
        if (IsRoot(dir)) {
            const std::optional<layout::Location> location =
                layout::Parse(absolute.lexically_relative(dir).generic_string());
            if (!location || location->kind != layout::Kind::kNode) {
                break;
            }
            return {dir, *location};
        }
    }
    throw std::runtime_error(file.string() + ": not a node of a mount of tfvfsd");
}

tensorflow::NodeDef ReadNode(const fs::path& file) {
    const std::ifstream in(file);
    std::stringstream text;
    text << in.rdbuf();
    tensorflow::NodeDef node;
    if (!in || !google::protobuf::TextFormat::ParseFromString(text.str(), &node)) {
        throw std::runtime_error(file.string() + ": cannot read the node");
    }
    return node;
}

// The paths of the inputs of the node in `file`, absolute, in their order,
// each once.
std::vector<fs::path> Inputs(const fs::path& file) {
    const NodeFile node = Locate(file);
    const bool in_function = !node.location.function.empty();
    std::vector<fs::path> paths;
    std::set<std::string> seen;
    const tensorflow::NodeDef def = ReadNode(file);
    for (const std::string& input : def.input()) {
        if (in_function && tfvfs::graph::IsArgument(input)) {
            continue;
        }
        const std::string path =
            layout::NodePath(node.location.function, tfvfs::graph::InputNode(input));
        if (seen.insert(path).second) {
            paths.push_back(node.root / path);
        }
    }
    return paths;
}

// As the user named the node: relative paths stay relative to here.
std::string Show(const fs::path& path, bool relative) {
    return relative ? path.lexically_relative(fs::current_path()).string() : path.string();
}

int RunInputs(const std::vector<std::string>& files, bool recursive) {
    std::set<fs::path> printed;
    for (const std::string& file : files) {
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
                std::printf("%s\n", Show(node, relative).c_str());
            }
            if (first || recursive) {
                for (const fs::path& input : Inputs(node)) {
                    queue.push_back(input);
                }
            }
            first = false;
        }
    }
    return 0;
}

} // namespace

int main(int argc, char* argv[]) {
    CLI::App app("The client of a mount of tfvfsd.", "tfvfs");
    app.set_version_flag("--version", "tfvfs 0.1.0");
    app.require_subcommand(1);
    bool recursive = false;
    std::vector<std::string> files;
    CLI::App* inputs = app.add_subcommand(
        "inputs",
        "the files of the inputs of a node, such as nodes/y.pbtxt, one per line;\n"
        "an argument of a function has no file and is left out"
    );
    inputs->add_flag("-r,--recursive", recursive, "the inputs of the inputs too, each once");
    inputs->add_option("node", files, "a node file of a mount")->type_name("<node>")->required();
    try {
        app.parse(argc, argv);
    } catch (const CLI::ParseError& error) {
        // --help and --version come as errors with the code 0.
        if (error.get_exit_code() == static_cast<int>(CLI::ExitCodes::Success)) {
            return app.exit(error);
        }
        std::fprintf(stderr, "tfvfs: %s\n", error.what());
        return 2;
    }
    try {
        return RunInputs(files, recursive);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "tfvfs: %s\n", error.what());
        return 1;
    }
}
