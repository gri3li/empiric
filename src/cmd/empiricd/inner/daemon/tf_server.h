// The server of TensorFlow: one task of the job "localhost", with gRPC. It runs
// graphs, and other programs reach it at grpc://<address>.

#pragma once

#include <string>

#include "tensorflow/c/c_api.h"

namespace empiric::cmd::empiricd::inner::daemon {

    class TfServer {
      public:
        // Makes and starts the server at `address`, "<host>:<port>", by which the
        // server reaches itself too; its threads run until the process ends. gRPC
        // listens on all the interfaces whatever the host: TensorFlow binds
        // 0.0.0.0:<port>, and a client can run any op, reading and writing files
        // too (ListenBinder changes where it listens). Throws
        // tf::Error("server: ..."), such as when the port is taken.
        //
        // TensorFlow cannot stop a server (TF_ServerStop: "Clean shutdown is not
        // currently implemented") and aborts on TF_DeleteServer of a running one,
        // so nothing frees the result: the server ends with the process.
        TF_Server* Start(const std::string& address) const;
    };

}
