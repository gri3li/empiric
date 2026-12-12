// The server of TensorFlow of a mount: one task on localhost, with gRPC. It
// runs the graph, and other programs reach it at grpc://localhost:<port>.

#ifndef TFVFS_CMD_TFVFSD_SERVER_H_
#define TFVFS_CMD_TFVFSD_SERVER_H_

#include "tensorflow/c/c_api.h"

namespace tfvfs {

// Makes and starts the server; its threads run until the process ends.
// Throws std::runtime_error, such as when the port is taken.
//
// TensorFlow cannot stop a server (TF_ServerStop: "Clean shutdown is not
// currently implemented") and aborts on TF_DeleteServer of a running one, so
// nothing stops it: it ends with the process.
TF_Server* StartServer(int port);

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_SERVER_H_
