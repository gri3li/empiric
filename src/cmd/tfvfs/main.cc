// tfvfs: the client of a mount of tfvfsd, for what files alone do not give.
//
//   tfvfs inputs [-r] <node>...
//
// prints the paths of the nodes that are inputs of <node>, a file such as
// nodes/y.pbtxt, one per line: `cat $(tfvfs inputs nodes/y.pbtxt)`. -r gives
// the inputs of the inputs too. It reads the files of the mount only.

#include <cstdio>
#include <cstring>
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

const char kUsage[] =
    "usage: tfvfs inputs [-r] <node>...\n"
    "\n"
    "The client of a mount of tfvfsd.\n"
    "\n"
    "commands:\n"
    "  inputs <node>...   the files of the inputs of a node, such as\n"
    "                     nodes/y.pbtxt, one per line; an argument of a\n"
    "                     function has no file and is left out\n"
    "    -r, --recursive  the inputs of the inputs too, each once\n"
    "  -h, --help         show this help\n"
    "  --version          show the version\n";

// A node file of a mount: the root of the mount, and where in it the node is.
struct NodeFile {
    fs::path root;
    layout::Location location;
};

bool IsRoot(const fs::path& dir) {
    std::error_code error;
    return fs::is_regular_file(dir / "graph.pbtxt", error) && fs::is_directory(dir / "nodes", error);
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
    std::ifstream in(file);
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
    std::vector<std::string> args(argv + 1, argv + argc);
    for (const std::string& arg : args) {
        if (arg == "-h" || arg == "--help") {
            std::fputs(kUsage, stdout);
            return 0;
        }
        if (arg == "--version") {
            std::puts("tfvfs 0.1.0");
            return 0;
        }
    }
    if (args.empty() || args[0] != "inputs") {
        std::fprintf(stderr, args.empty() ? "tfvfs: a command is required, see --help\n"
                                          : "tfvfs: unknown command %s, see --help\n",
                     args.empty() ? "" : args[0].c_str());
        return 2;
    }
    bool recursive = false;
    std::vector<std::string> files;
    for (size_t i = 1; i < args.size(); ++i) {
        if (args[i] == "-r" || args[i] == "--recursive") {
            recursive = true;
        } else if (args[i][0] == '-') {
            std::fprintf(stderr, "tfvfs: unknown option %s, see --help\n", args[i].c_str());
            return 2;
        } else {
            files.push_back(args[i]);
        }
    }
    if (files.empty()) {
        std::fputs("tfvfs: inputs needs a node, see --help\n", stderr);
        return 2;
    }
    try {
        return RunInputs(files, recursive);
    } catch (const std::exception& error) {
        std::fprintf(stderr, "tfvfs: %s\n", error.what());
        return 1;
    }
}
