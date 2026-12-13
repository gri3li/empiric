# src/lib/tree/

## Purpose

The tree of a mount, made from a graph: the entry of a path, with the text of a
file and the names in a directory.

## Rules

- The layout is of [layout/](../layout/README.md); this module gives what is
  there: a node is its `NodeDef` in the text format of protobuf, `graph.pbtxt`
  the whole `GraphDef`, `functions/<f>.pbtxt` the `FunctionDef` without
  `node_def`.
- Nothing is kept: `Resolve()` makes the entry at each request. The caller
  keeps the graph from changing meanwhile.
- No FUSE and no locks: an `Entry` is a mode, a text and names, and a command
  turns it into what it serves.
- The tree is read-only: files are `0444`, directories `0555`.
- `functions/` has a directory and a file for each function, even with an
  empty body.
