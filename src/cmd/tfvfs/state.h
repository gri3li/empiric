// The state of a mount: the GraphDef, the only source of truth, and indexes of
// it by name. FUSE passes it to the operations as private_data.

#ifndef TFVFS_CMD_TFVFS_STATE_H_
#define TFVFS_CMD_TFVFS_STATE_H_

#include <map>
#include <shared_mutex>
#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace tfvfs {

// Nodes by name, with the scopes: "dense/MatMul". Sorted, so the nodes of a
// scope are next to each other.
using NodeIndex = std::map<std::string, const tensorflow::NodeDef*>;

struct FunctionIndex {
    const tensorflow::FunctionDef* def;
    NodeIndex nodes; // of its body
};

struct State {
    // Readers take it shared; a change of the graph takes it alone, and then
    // calls Reindex().
    mutable std::shared_mutex mutex;
    tensorflow::GraphDef def;
    // Point into `def`.
    NodeIndex nodes;
    std::map<std::string, FunctionIndex> functions;
};

// Makes the indexes of state.def anew.
void Reindex(State& state);

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFS_STATE_H_
