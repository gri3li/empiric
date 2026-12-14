// What a client of a mount of empiricd needs from the files alone: where the
// root of the mount is, which node a file is, and the address of the server.

#pragma once

#include <filesystem>
#include <string>

#include "layout/layout.h"

namespace empiric::client {

// A node file of a mount: the root of the mount, and where in it the node is.
struct NodeFile {
    std::filesystem::path root;
    layout::Location location;
};

// The root of the mount above `file` (the nearest directory with graph.pbtxt
// and nodes/), and the node of `file` there. Throws std::runtime_error when
// `file` is not a node file of a mount.
NodeFile Locate(const std::filesystem::path& file);

// The text of the file `name` in the directory `root`, such as graph.pbtxt.
// Throws std::runtime_error.
std::string ReadFile(const std::filesystem::path& root, const std::string& name);

// The address of the server of the mount at `root`, from its file server:
// "grpc://localhost:<port>". Throws std::runtime_error.
std::string Server(const std::filesystem::path& root);

} // namespace empiric::client
