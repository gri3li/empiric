# src/cmd/empiricd/

## Purpose

Mounts a graph as a file system, where changing a file changes the graph, and
runs a TensorFlow server for it, in the foreground.

## Subfolders

```
main.cc         the command line, then the start and the loop of FUSE
container.h     the objects of the process
handlers/       the FUSE operations, one header per operation
unit_mount.h    a mount for the unit tests: the container and the operations, no FUSE
inner/graph/    the definition and its changes
inner/files/    the open files and what reads and commits them
inner/daemon/   what the process needs to start and serve
```

## Rules

The rules of the code are in [src/](../../README.md), those of a program and
its command line in [src/cmd/](../README.md).

- empiricd is one long process: `Container` makes its objects once, in the
  order of their dependencies, and hands them out. A class takes what it
  depends on in its constructor; only `main()` and the handlers see the
  container.
- A handler is one operation of FUSE per header, named after its field in
  `fuse_operations`; `flush.h` has `fsync` too, `mkdir.h` has `rmdir` and `chmod.h`
  has `chown`. It
  takes what it needs from the container and returns 0 or `-errno`.
- The `GraphDef` is the truth of the definition
  ([Architecture](../../../docs/architecture.md)). Every change goes through
  `graph::Committer`, so it is saved whole or not at all. The graph may be broken:
  a commit refuses only what is wrong in a written node itself.
- Resources are read from the server on each open: empiricd keeps no copy.
- The server listens on loopback unless `--listen` says otherwise, since its
  clients can run any op. `tests/listen-*.test.sh` check where it really
  listens: run them after a change of the version of TensorFlow.
- A test of what a user sees in the files calls `UnitMount`, not the classes: it
  stays when they change. A class with cases of its own is tested alone too. What
  the kernel and the usual tools add, such as `sed -i`, is of [tests/](../../../tests/README.md).
- `inner/files/fuse_api.h` is where FUSE is included from.
- The options are declared in `main()`, as [src/cmd/](../README.md) says;
  `main()` passes their values on, and FUSE gets the arguments empiricd makes
  from them.
- What a user sees is described in
  [docs/commands/empiricd.md](../../../docs/commands/empiricd.md) and
  [docs/concepts.md](../../../docs/concepts.md); what a class does, in the
  comment of its header.
