# src/lib/tf/

## Purpose

The C API of TensorFlow for the commands: its errors as exceptions, and a
server.

## Rules

- Only this module, the check of [definition/](../definition/README.md) (`check.h`),
  [resources/](../resources/README.md), [tensor/](../tensor/README.md) and
  [version/](../version/README.md) call the C API: this one has what is not of a
  graph (errors, the server), `definition` the graph, `resources` the actions on
  the server, `tensor` the text of a tensor, `version` the version of TensorFlow. Other code gets the types through their headers. A command
  with them links `libtensorflow_cc` and `libtensorflow_framework`.
- A call fills a `Status`; `Status::Check("<what>")` throws `tf::Error` with
  `<what>: <message of TensorFlow>`.
- An object of the C API has one owner that frees it, except a running
  `TF_Server`: TensorFlow cannot stop one and aborts on `TF_DeleteServer`, so
  it ends with the process.
- `StartServer(address)` makes one task of the job `localhost` with gRPC, at
  `<host>:<port>`, by which the server reaches itself too. TensorFlow binds
  `0.0.0.0:<port>` whatever the host, and a client can run any operation,
  reading and writing files included: where it really listens is the
  command's, as empiricd does with its own `bind()`.
- A wrapper is added when code needs it, not ahead.
