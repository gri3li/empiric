// The tree of a mount, made on demand from a graph: nothing of it is kept
// between requests. The meaning of paths is in layout/layout.h.

#ifndef TFVFS_TREE_TREE_H_
#define TFVFS_TREE_TREE_H_

#include <sys/stat.h>

#include <optional>
#include <string>
#include <vector>

#include "graph/graph.h"

namespace tfvfs::tree {

// An entry of the tree: a directory or a file.
struct Entry {
    mode_t mode;
    std::string content;            // the text of a file
    std::vector<std::string> names; // in a directory, when asked for
};

// The entry at `path`, such as "/nodes/y.pbtxt"; none if there is no such
// path. `list` asks for the names in a directory. The caller keeps `graph`
// from changing meanwhile.
std::optional<Entry> Resolve(const graph::Graph& graph, const std::string& path, bool list);

} // namespace tfvfs::tree

#endif // TFVFS_TREE_TREE_H_
