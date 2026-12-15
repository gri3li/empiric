// The tree of a mount, made on demand from a graph: nothing of it is kept
// between requests. The meaning of paths is in layout/layout.h.

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <sys/stat.h>
#include <vector>

#include "definition/definition.h"

namespace empiric::tree {

// An entry of the tree: a directory or a file.
struct Entry {
    mode_t mode;
    std::string content; // the text of a file
    std::vector<std::string> names; // in a directory, when asked for
    // In nanoseconds since the epoch: of a node, its own (definition/times.h);
    // of graph.pbtxt and of a directory, the last change of the graph; of what
    // is not of the graph, such as server, the time of the file of the graph.
    int64_t mtime = 0;
    int64_t ctime = 0;
};

// The entry at `path`, such as "/nodes/y.pbtxt"; none if there is no such
// path. `list` asks for the names in a directory. `server` is the text of the
// file server, the address of the server of the mount. The caller keeps
// `graph` from changing meanwhile.
std::optional<Entry> Resolve(
    const definition::Graph& graph,
    const std::string& server,
    const std::string& path,
    bool list
);

} // namespace empiric::tree
