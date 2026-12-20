// What a client of a mount of empiricd needs from the files alone: where the
// root of the mount is, which node a file is, the graph, and the address of the
// server.

#pragma once

#include <filesystem>
#include <string>

#include "layout/layout.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::client {

// A node file of a mount: the root of the mount, and where in it the node is.
struct NodeFile {
    std::filesystem::path root;
    layout::Location location;
};

// The root of the mount above `file` (the nearest directory with .empiric/,
// as git finds .git/), and the node of `file` there. Throws std::runtime_error when
// `file` is not a node file of a mount.
NodeFile Locate(const std::filesystem::path& file);

// A function of a mount, as a command names it: by a path of library/, such
// as library/f or library/f/function.pbtxt, or by its name alone, f, in the
// mount of the current directory. A location of kind kFunctionDir, whether
// the function exists or not: that is for the graph to tell. Throws
// std::runtime_error out of a mount.
NodeFile LocateFunction(const std::string& function);

// As Locate, for a node file or a directory of nodes: nodes/ or a scope in it
// or in library/<f>/nodes/, a location of kind kScope.
NodeFile LocateNodes(const std::filesystem::path& path);

// The text of the file `name` in the directory `root`, such as graph.pbtxt.
// Throws std::runtime_error.
std::string ReadFile(const std::filesystem::path& root, const std::string& name);

// The address of the server of the mount at `root`, from its file
// .empiric/server: "grpc://localhost:<port>". Throws std::runtime_error.
std::string Server(const std::filesystem::path& root);

// The directory of the events of TensorBoard of the mount at `root`, from its
// file .empiric/logdir. Throws std::runtime_error.
std::string Logdir(const std::filesystem::path& root);

// The whole graph of the mount at `root`, read once from its graph.pbtxt: one
// version of it, however it changes after. Throws std::runtime_error.
tensorflow::GraphDef ReadGraph(const std::filesystem::path& root);

// Writes `text` to the node file `path`, as cp does, and tells of an error
// of close(), where empiricd refuses a change: a new file when `create`, which
// must not exist, else one that exists, replaced. Throws std::runtime_error
// that names the file and the errno.
void WriteNode(const std::filesystem::path& path, const std::string& text, bool create);

// A path to print, as the user gave the node: relative to the current
// directory when `relative`, else absolute.
std::string Display(const std::filesystem::path& path, bool relative);

} // namespace empiric::client
