# src/cmd/tfvfs/

## Purpose

The client of a mount of [tfvfsd](../tfvfsd/README.md): what files alone do
not give.

## Rules

- `tfvfs inputs [-r] <node>...` prints the files of the inputs of a node, one
  per line, so that `cat $(tfvfs inputs nodes/y.pbtxt)` works. `-r` gives the
  inputs of the inputs too. Each file is printed once.
- A relative path gives relative paths, from the current directory; an
  absolute one gives absolute paths.
- It reads the files of the mount only: no connection to tfvfsd. The root of
  the mount is the nearest directory above the node with `graph.pbtxt` and
  `nodes/`.
- An input `x`, `x:1` or `^x` is the node `x`. In the body of a function,
  `mul:z:0` is the node `mul`, and an argument has no file: it is left out.
- The names and paths are of [src/lib/layout/](../../lib/layout/README.md) and
  [src/lib/graph/](../../lib/graph/README.md), as in tfvfsd.
- The command line is of [CLI11](https://github.com/CLIUtils/CLI11), with
  `inputs` as a subcommand. A wrong command line exits 2, a file that is not a
  node 1.
