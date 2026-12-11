# src/cmd/tfvfs/

## Purpose

Mounts a graph as a read-only file system.

## Rules

- The arguments: `tfvfs <graph> <dir> [options of FUSE]`. A graph is a
  `GraphDef` of TensorFlow: text if its name ends in `.pbtxt`, binary otherwise.
- The tree is made once, at the start, from the graph of
  [src/lib/graph/](../../lib/graph/README.md); the requests of FUSE only read it.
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
