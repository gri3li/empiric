# src/lib/

## Purpose

The modules the commands share, a directory per module.

## Subfolders

- [attr](attr/README.md) — the attributes of a node from short text, by the
  types of its op.
- [boards](boards/README.md) — the processes of TensorBoard on this
  machine, from `/proc`: their logdir, address and graph.
- [cli11](cli11/README.md) — CLI11, compiled once, and the layout of `--help`.
- [client](client/README.md) — what a client of a mount needs from its
  files: the root, a node file, the address of the server.
- [definition](definition/README.md) — the definition: a `GraphDef` with
  indexes of names, the syntax of inputs, its changes, its text, and its check
  by TensorFlow.
- [endpoint](endpoint/README.md) — an address to listen at, as `--listen`
  gives it: parsed, checked free, and who holds it.
- [events](events/README.md) — the events of TensorBoard that empiric
  writes, the graph of a mount, and reads, the tags of a logdir.
- [layout](layout/README.md) — what a path of a mount means, the path of a
  node.
- [log](log/README.md) — the messages of a command, TensorFlow, gRPC and FUSE on stderr, and `-v`.
- [mounts](mounts/README.md) — the mounts of empiricd on this machine, from
  `/proc`: their graph, directory and process.
- [resources](resources/README.md) — the resources of the server, read and
  destroyed there.
- [probe](probe/README.md) — ops after an output of a run that sum its
  tensor up on the server: DebugNumericSummaryV2, by its modes.
- [spawn](spawn/README.md) — a program in the background, in a session of
  its own, with its log: empiricd and TensorBoard.
- [style](style/README.md) — the colors of what a command prints, by role,
  and `--color`.
- [tensor](tensor/README.md) — a tensor as text, both ways, and in a file, .npy or .pb.
- [tf](tf/README.md) — the C API of TensorFlow: its errors, a server.
- [tfdbg](tfdbg/README.md) — the dumps of Debugger V2 of TensorBoard for
  `empiric node run --debug`: its debug ops, its graphs, the flush of the
  server.
- [tree](tree/README.md) — the tree of a mount, made from a graph.
- [version](version/README.md) — the versions of empiric and TensorFlow, for `--version`.
- [walk](walk/README.md) — the nodes around a node of a graph: its inputs,
  its consumers, the placeholders a run of it needs.

## Rules

- `make` puts all the modules into `build/libtf.a`, and a command gets only what
  it uses.
- A header is included with the name of the module:
  `#include "definition/definition.h"`.
- A module does not depend on [a command](../cmd/README.md). It may use other
  modules, without cycles.
- The files are right in the directory of the module: `make` does not look
  deeper.
- A new module comes with a `README.md` and a line in Subfolders.
