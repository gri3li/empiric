# src/lib/tf/

## Purpose

TensorFlow's C API for the commands: its errors as exceptions, and a server.

## Rules

- Only this module, the check in [definition/](../definition/README.md)
  (`check.h`), [resources/](../../cmd/empiricd/inner/resources/action.h) of empiricd,
  [tensor/](../tensor/README.md), [version/](../version/README.md) and
  `OpRegistry` of [src/inner/](../../inner/README.md) call the C API. This one covers what is not about a graph (errors, the server);
  `definition` covers the graph, `resources` of empiricd the actions on the server,
  `tensor` the text form of a tensor, and `version` the TensorFlow version.
  Other code uses the types through their headers. A command that uses them
  links `libtensorflow_cc` and `libtensorflow_framework`.
- A call fills in a `Status`; `Status::Check("<what>")` throws a `tf::Error`
  with `<what>: <TensorFlow message>`.
- The message is cleaned up by `Clean()` first. A TensorFlow server appends
  "Recent warning and error logs" from its own log, including other calls, so
  an error of one run could mention another; and "=== Source Location Trace
  ===", lines of its source code. Both are removed, as are the task prefix
  `From /job:...:` and all root errors except the first. `[[{{node y}}]]`
  becomes `(node y)`, and is removed for TensorFlow's internal nodes, such as
  `_send_v_0`. The same goes for the `OpDef` that TensorFlow appends to a node
  error, `while building NodeDef 'm' using Op<...>` or `; NodeDef: ...
  Op<...>`, which is hundreds of characters long; `2 errors while building
  ...` keeps only the errors.
- Every C API object has one owner that frees it, except a running
  `TF_Server`: TensorFlow cannot stop one and aborts on `TF_DeleteServer`, so
  the server lives until the process exits.
- `StartServer(address)` creates a single gRPC task of the `localhost` job at
  `<host>:<port>`, which the server also uses to reach itself. TensorFlow binds
  `0.0.0.0:<port>` whatever the host, and a client can run any op, including
  reading and writing files, so restricting where it actually listens is up
  to the command; empiricd does this with its own `bind()`.
- A wrapper is added when code needs it, not in advance.
