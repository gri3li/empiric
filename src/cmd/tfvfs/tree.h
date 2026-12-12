// The tree of the file system: made once from the graph, then only read by the
// operations of FUSE in operations/.

#ifndef TFVFS_CMD_TFVFS_TREE_H_
#define TFVFS_CMD_TFVFS_TREE_H_

#include <sys/stat.h>

#include <map>
#include <string>

#include "graph/graph.h"

namespace tfvfs {

// An entry of the tree: a directory, a file, or a link; `content` is the text
// of a file and the target of a link.
struct Entry {
    mode_t mode;
    std::string content;
};

// The tree, by path. A directory's entries are next to each other in it.
extern std::map<std::string, Entry> g_tree;

// Fills g_tree from the graph.
void MakeTree(const Graph& graph);

// The entry at `path`; null if there is none.
const Entry* Find(const char* path);

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFS_TREE_H_
