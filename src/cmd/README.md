# src/cmd/

## Purpose

The commands of the project, a directory per command.

## Subfolders

- [tfvfs](tfvfs/README.md) — the client of a mount: the inputs of a node.
- [tfvfsd](tfvfsd/README.md) — mounts a graph as a file system and serves it.

## Rules

- `make` builds `<name>/` into `build/bin/<name>`.
- A command has a `main.cc`: `make` finds the commands by it. Other `.cc` files
  of the directory are linked in too; `make` does not look into subfolders.
- Files of the command include each other by a relative path:
  `#include "../tree.h"`.
- A command reads its arguments and puts the modules together. What a second
  command could need goes to [src/lib/](../lib/README.md).
- Commands do not include code of each other.
- A library that only one command needs is named in the `Makefile`:

  ```make
  build/bin/tfvfsd: LDLIBS += $(shell pkg-config --libs fuse3)
  ```

- A new command comes with a `README.md` and a line in Subfolders.
