# src/cmd/tfvfsd/

## Purpose

Mounts a graph as a read-only file system and runs a server of TensorFlow for
it, in the foreground.

## Subfolders

- `operations/` — the operations of FUSE, a header per operation.

## Rules

- The files: `main.cc` starts the server and FUSE, `settings.cc` has the
  options, `state.h` holds the graph and the server, `tree.cc` turns a path
  into an entry, `operations/` has an operation of FUSE per header, named as
  the field of `fuse_operations`: `getattr.h`, `readlink.h`, `read.h`,
  `readdir.h`.
- The graph is of [src/lib/graph/](../../lib/graph/README.md), the server of
  [src/lib/tf/](../../lib/tf/README.md); this command puts them together with
  FUSE.
- `FUSE_USE_VERSION` is set in `fuse_api.h` only; other files include
  it instead of `fuse.h`.
- The options are in one table in `settings.cc`, with
  [src/lib/cli/](../../lib/cli/README.md): each has a flag, a variable
  `TFVFS_*` and a default, and `tfvfsd --help` is made from the table. A wrong
  command line exits 2.
- FUSE gets no arguments of the user: `main.cc` makes them from the settings,
  such as `-d` for `--debug`. A new option of FUSE is a new line of the table.
- A graph is a `GraphDef` of TensorFlow: text if its name ends in `.pbtxt`,
  binary otherwise. `graph::Load()` reads it and makes the indexes; an error is
  the message of TensorFlow, which names the file.
- tfvfsd runs in the foreground, as a service in a container does, and never
  forks. `main()` goes straight through: settings, graph, server, mount, the
  loop of FUSE, unmount. A graph that cannot be read, a taken port or a bad
  mount point exits 1 before anything is mounted.
- SIGINT, SIGTERM, SIGHUP or `fusermount3 -u` end the loop; tfvfsd unmounts
  and exits 0. A signal that the parent ignores, such as SIGINT of `cmd &` in
  a shell without job control, stays ignored.
- The server starts with these signals blocked, so its threads keep them
  blocked and they come to the main thread, where the loop waits.
- A mount runs a server of TensorFlow (`tf::StartServer()`). Clients reach it
  at `grpc://localhost:<port>`; it listens on all the interfaces, and a client
  can run any operation, reading and writing files included. Nothing stops it:
  it ends with the process.
- The `GraphDef` is the only source of truth. It is in `State::graph` with
  indexes of names; `fuse_new()` passes the state to the operations as
  `private_data`.
- The tree is not kept: `Resolve()` makes the entry of a path from the graph at
  each request, the text of a file too.
- An operation reads the state under `std::shared_lock` of `State::mutex`; a
  change of the graph takes the lock alone and calls `graph::Reindex()`.
- Nothing writes to the file system.
- A scope is a directory: the node `layer/mul` is `nodes/layer/mul/`.
- An input is a link to its node. The number of the output (`x:1`) and the `^`
  of a control input are in `def` only. In the body of a function an input `x`
  is an argument and `mul:z:0` an output of the node `mul`.
- A function of the library is `functions/<name>/`, with `def`, `signature`,
  `attrs/`, `args/`, `results/` and `nodes/`. Its nodes are as in `nodes/`, and
  an input from an argument links to `args/<name>`.
- A node that calls a function has `calls/<attribute>`, or `calls/op` when its
  operation is the function: a link to `functions/<name>`. An attribute with a
  list of functions gives `calls/<attribute>.0`, `.1`, ...
- `functions/` is there even when the graph has no functions. The gradients of
  the `library` are not read.
