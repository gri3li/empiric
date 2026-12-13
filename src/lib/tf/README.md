# src/lib/tf/

## Purpose

The C API of TensorFlow for the commands: its errors as exceptions, and a
server.

## Rules

- This module is the only place that calls the C API; other code gets its
  types, such as `TF_Server*`, through the headers of the module. A command
  with it links `libtensorflow_cc` and `libtensorflow_framework`.
- A call fills a `Status`; `Status::Check("<what>")` throws `tf::Error` with
  `<what>: <message of TensorFlow>`.
- An object of the C API has one owner that frees it, except a running
  `TF_Server`: TensorFlow cannot stop one and aborts on `TF_DeleteServer`, so
  it ends with the process.
- `StartServer()` makes one task of the job `localhost` with gRPC. TensorFlow
  binds `0.0.0.0:<port>`, and a client can run any operation, reading and
  writing files included.
- A wrapper is added when code needs it, not ahead.
