# src/lib/

## Purpose

The modules shared by the commands, one directory per module. This code moves
to [src/components/](../components/README.md), a class at a time; new code
starts there.

## Subfolders

- [attr](attr/README.md) — node attributes from short text, based on the
  types of the node's op.
- [boards](boards/README.md) — the TensorBoard processes on this machine,
  read from `/proc`: their logdir, address and graph.
- [cli11](cli11/README.md) — CLI11, compiled once, and the `--help` layout.
- [client](client/README.md) — what a mount client needs from the mount's
  files: the root, a node file, the server address.
- [definition](definition/README.md) — the definition: a `GraphDef` with name
  indexes, the input syntax, edits, the text form, and the TensorFlow check.
- [endpoint](endpoint/README.md) — an address to listen on, as given by
  `--listen`: parsed, checked to be free, and who holds it if not.
- [events](events/README.md) — TensorBoard events: those empiric writes (the
  graph of a mount) and those it reads (the tags in a logdir).
- [layout](layout/README.md) — what a path in a mount means, and the path of
  a node.
- [log](log/README.md) — messages from a command, TensorFlow, gRPC and FUSE on
  stderr, and `-v`.
- [mounts](mounts/README.md) — the empiricd mounts on this machine, read from
  `/proc`: their graph, directory and process.
- [resources](resources/README.md) — the server's resources, read and
  destroyed on the server.
- [probe](probe/README.md) — ops added after an output of a run that
  summarize its tensor on the server: DebugNumericSummaryV2 and its modes.
- [spawn](spawn/README.md) — a program in the background, in its own session,
  with its log: empiricd and TensorBoard.
- [style](style/README.md) — the colors of command output, by role, and
  `--color`.
- [tensor](tensor/README.md) — a tensor as text, in both directions, and in a
  `.npy` or `.pb` file.
- [tf](tf/README.md) — the TensorFlow C API: its errors, a server.
- [tfdbg](tfdbg/README.md) — TensorBoard Debugger V2 dumps for
  `empiric node run --debug`: the debug ops, the graphs, the server flush.
- [tree](tree/README.md) — the tree of a mount, built from a graph.
- [version](version/README.md) — the versions of empiric and TensorFlow, for
  `--version`.
- [walk](walk/README.md) — the nodes around a node of a graph: its inputs,
  its consumers, the placeholders a run of it needs.

## Rules

- `make` puts all the modules into `build/libempiric.a`, so a command links
  only what it uses.
- A header is included with the module name:
  `#include "definition/definition.h"`.
- A module does not depend on [a command](../cmd/README.md). It may use other
  modules and [components](../components/README.md), without cycles.
- The files sit directly in the module directory: `make` does not look
  deeper.
- A new module comes with a `README.md` and a line in Subfolders.
