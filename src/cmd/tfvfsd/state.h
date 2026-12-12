// The state of a mount: the GraphDef, the only source of truth, indexes of it
// by name, and the server of TensorFlow. fuse_new() passes it to the operations
// as private_data.

#ifndef TFVFS_CMD_TFVFSD_STATE_H_
#define TFVFS_CMD_TFVFSD_STATE_H_

#include <map>
#include <shared_mutex>
#include <string>

#include "tensorflow/c/c_api.h"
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

    // The server of TensorFlow at localhost:<port>, started before the mount.
    // gRPC listens on all the interfaces: TensorFlow binds 0.0.0.0:<port>.
    TF_Server* server = nullptr;
};

// Reads the GraphDef in `path` into state.def, then calls Reindex(): text if
// the name ends in .pbtxt, binary otherwise. Throws std::runtime_error with the
// message of TensorFlow, which names the file.
void Load(State& state, const std::string& path);

// Makes the indexes of state.def anew.
void Reindex(State& state);

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_STATE_H_
