// The tree of the file system, made on demand from the GraphDef of the graph:
// nothing of it is kept between requests.
//
//   nodes/y/def          the whole node, as in the GraphDef
//   nodes/y/op           Mul
//   nodes/y/attrs/T      type: DT_FLOAT
//   nodes/y/inputs/0     -> ../../x
//   nodes/y/calls/f      -> ../../../functions/f, when y calls a function
//
//   functions/f/def          the whole function, as in the GraphDef
//   functions/f/signature    its inputs, outputs and attributes
//   functions/f/attrs/<a>    an attribute of the function
//   functions/f/args/x       an input argument
//   functions/f/results/r    -> ../nodes/mul, the source of an output
//   functions/f/nodes/...    the nodes of its body, as in nodes/

#ifndef TFVFS_CMD_TFVFSD_TREE_H_
#define TFVFS_CMD_TFVFSD_TREE_H_

#include <sys/stat.h>

#include <optional>
#include <string>
#include <vector>

#include "graph/graph.h"

namespace tfvfs {

// An entry of the tree: a directory, a file, or a link.
struct Entry {
    mode_t mode;
    std::string content;            // the text of a file, the target of a link
    std::vector<std::string> names; // in a directory, when asked for
};

// The entry at `path`, such as "/nodes/y/op"; none if there is no such path.
// `list` asks for the names in a directory. The caller keeps `graph` from
// changing meanwhile.
std::optional<Entry> Resolve(const graph::Graph& graph, const std::string& path, bool list);

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_TREE_H_
