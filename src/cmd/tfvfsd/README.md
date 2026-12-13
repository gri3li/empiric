# src/cmd/tfvfsd/

## Purpose

Mounts a graph as a read-only file system and runs a server of TensorFlow for
it, in the foreground.

## Subfolders

- `operations/` — the operations of FUSE, a header per operation.

## Rules

- The files: `main.cc` starts the server and FUSE, `settings.cc` has the
  options, `model.cc` holds the graph and changes it, `operations/` has an
  operation of FUSE per header, named as the field of `fuse_operations`:
  `getattr.h`, `read.h`, `readdir.h`.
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
- The `GraphDef` is the only source of truth. It is in the `Model` with
  indexes of names and a compiled copy of it (a `runtime::Runtime`) with a
  session on the server of the mount; `fuse_new()` passes the model to the
  operations as `private_data`.
- A graph that TensorFlow does not accept, such as with an operation it does
  not know, is shown read-only: tfvfsd says why at the start, and a change
  gives `EROFS`.
- Every change goes through one `Commit()`: the structural change of a copy of
  the `GraphDef` ([graph/edit.h](../../lib/graph/edit.h)), the check of
  TensorFlow in a runtime, the save to the file of `--graph`, and then, under
  the lock, the new graph and runtime in place. A refusal at any of them
  changes nothing: `ChangeError` with `ENOENT`, `EEXIST`, `EBUSY`, `EINVAL`
  (TensorFlow refused) or `EIO` (no save).
- A new node goes into the running graph (`Extend()`), so its session goes on.
  A change of a node, a removal or a renaming makes a new runtime; a run
  holds the old one until it ends.
- The saved file is the `GraphDef` as tfvfsd keeps it: the comments of a
  `.pbtxt` go, and a changed node has all its attributes.
- Changes come one by one, under `Model::writer_`; readers do not wait for the
  check of TensorFlow, only for the moment the change is put in place.
- The tree is of [src/lib/tree/](../../lib/tree/README.md), and what a path
  means of [src/lib/layout/](../../lib/layout/README.md). It is not kept:
  `tree::Resolve()` makes the entry of a path from the graph at each request.
- An operation reads the graph through `Model::Read()`, under a shared lock.
- Nothing writes to the file system yet: the changes of the model have no
  operation of FUSE.
- The gradients of the `library` are not read.
