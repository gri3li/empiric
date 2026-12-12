# src/cmd/tfvfs/

## Purpose

Mounts a graph as a read-only file system.

## Subfolders

- `operations/` — the operations of FUSE, a header per operation.

## Rules

- The files: `main.cc` reads the arguments and starts FUSE, `state.cc` holds
  the graph, `tree.cc` turns a path into an entry, `operations/` has an
  operation of FUSE per header, named as the field of `fuse_operations`:
  `init.h`, `getattr.h`, `readlink.h`, `read.h`, `readdir.h`.
- `FUSE_USE_VERSION` is set in `fuse_api.h` only; other files include
  it instead of `fuse.h`.
- The arguments: `tfvfs <graph> <dir> [-o port=<port>] [options of FUSE]`. A
  graph is a `GraphDef` of TensorFlow: text if its name ends in `.pbtxt`,
  binary otherwise. `port` is of the server, 2222 by default; `fuse_opt_parse`
  takes it out before `fuse_main`.
- A mount runs a server of TensorFlow (`server.cc`, the C API): one task of the
  job `localhost`, with gRPC. Clients reach it at `grpc://localhost:<port>`.
  gRPC listens on all the interfaces (TensorFlow binds `0.0.0.0`), and a client
  can run any operation, reading and writing files included.
- The server starts in the operation `init`: FUSE calls it after it goes to the
  background with `fork()`, and threads started before would be lost. When it
  cannot start, such as on a taken port, the mount ends with exit code 1; the
  message is seen with `-f` only.
- Nothing stops the server: TensorFlow cannot stop one cleanly, and aborts on
  `TF_DeleteServer` of a running one. It ends with the process, at the unmount.
- The `GraphDef` of [src/lib/graph/](../../lib/graph/README.md) is the only
  source of truth. It is in `State` with indexes of names that point into it;
  `fuse_main` passes the state to the operations as `private_data`.
- The tree is not kept: `Resolve()` makes the entry of a path from the graph at
  each request, the text of a file too.
- An operation reads the state under `std::shared_lock` of `State::mutex`; a
  change of the graph takes the lock alone and calls `Reindex()`.
- Nothing writes to the file system.
- A scope is a directory: the node `layer/mul` is `nodes/layer/mul/`.
- An input is a link to its node. The number of the output (`x:1`) and the `^`
  of a control input are in `def` only.
- A function of the library is `functions/<name>/`, with `def`, `signature`,
  `attrs/`, `args/`, `results/` and `nodes/`. Its nodes are as in `nodes/`, and
  an input from an argument links to `args/<name>`.
- A node that calls a function has `calls/<attribute>`, or `calls/op` when its
  operation is the function: a link to `functions/<name>`.
- `functions/` is there even when the graph has no functions.
