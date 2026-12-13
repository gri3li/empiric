// A server of TensorFlow: one task of the job "localhost", with gRPC. It runs
// graphs, and other programs reach it at grpc://localhost:<port>.

#ifndef TFVFS_TF_SERVER_H_
#define TFVFS_TF_SERVER_H_

#include "tensorflow/c/c_api.h"

namespace tfvfs::tf {

// Makes and starts the server; its threads run until the process ends. gRPC
// listens on all the interfaces: TensorFlow binds 0.0.0.0:<port>. Throws
// Error("server: ..."), such as when the port is taken.
//
// TensorFlow cannot stop a server (TF_ServerStop: "Clean shutdown is not
// currently implemented") and aborts on TF_DeleteServer of a running one, so
// nothing frees the result: the server ends with the process.
TF_Server* StartServer(int port);

} // namespace tfvfs::tf

#endif // TFVFS_TF_SERVER_H_
