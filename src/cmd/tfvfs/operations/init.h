// The operation init of FUSE: starts the server of TensorFlow.
//
// FUSE calls it after it goes to the background with fork(), and threads do
// not survive a fork: so the server starts here, not before fuse_main.

#ifndef TFVFS_CMD_TFVFS_OPERATIONS_INIT_H_
#define TFVFS_CMD_TFVFS_OPERATIONS_INIT_H_

#include <cstdio>
#include <exception>

#include "../fuse_api.h"
#include "../server.h"
#include "../state.h"

namespace tfvfs {

// Returns the state: FUSE gives it to the other operations as private_data.
inline void* Init(fuse_conn_info*, fuse_config*) {
    fuse_context* context = fuse_get_context();
    State& state = *static_cast<State*>(context->private_data);
    try {
        state.server = StartServer(state.port);
    } catch (const std::exception& error) {
        // Seen with -f only: in the background stderr goes nowhere.
        state.server_error = error.what();
        std::fprintf(stderr, "tfvfs: %s\n", error.what());
        fuse_exit(context->fuse);
    }
    return &state;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFS_OPERATIONS_INIT_H_
