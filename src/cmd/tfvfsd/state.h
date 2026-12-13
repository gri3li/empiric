// The state of a mount: the graph, the only source of truth, and the server of
// TensorFlow. fuse_new() passes it to the operations as private_data.

#ifndef TFVFS_CMD_TFVFSD_STATE_H_
#define TFVFS_CMD_TFVFSD_STATE_H_

#include <shared_mutex>

#include "graph/graph.h"
#include "tf/server.h"

namespace tfvfs {

struct State {
    // Readers take it shared; a change of the graph takes it alone, and then
    // calls graph::Reindex().
    mutable std::shared_mutex mutex;
    graph::Graph graph;

    // The server of TensorFlow at localhost:<port>, started before the mount.
    TF_Server* server = nullptr;
};

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_STATE_H_
