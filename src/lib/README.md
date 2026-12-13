# src/lib/

## Purpose

The modules the commands share, a directory per module.

## Subfolders

- [cli](cli/README.md) — options of a command, its variables and `--help`.
- [graph](graph/README.md) — a `GraphDef` with indexes of names, the syntax of
  inputs, and its changes.
- [layout](layout/README.md) — what a path of a mount means, the path of a
  node.
- [runtime](runtime/README.md) — a compiled graph and its session.
- [tf](tf/README.md) — the C API of TensorFlow: its errors, a server.
- [tree](tree/README.md) — the tree of a mount, made from a graph.

## Rules

- `make` puts all the modules into `build/libtf.a`, and a command gets only what
  it uses.
- A header is included with the name of the module: `#include "cli/cli.h"`.
- The include guard says where the header is: `TFVFS_<MODULE>_<FILE>_H_`.
- A module does not depend on [a command](../cmd/README.md). It may use other
  modules, without cycles.
- The files are right in the directory of the module: `make` does not look
  deeper.
- A new module comes with a `README.md` and a line in Subfolders.
