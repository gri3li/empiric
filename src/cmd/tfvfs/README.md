# src/cmd/tfvfs/

## Purpose

Mounts a graph as a read-only file system.

## Rules

- The tree is made once, at the start, from the graph of
  [src/lib/graph/](../../lib/graph/README.md); the requests of FUSE only read it.
- Nothing writes to the file system.
