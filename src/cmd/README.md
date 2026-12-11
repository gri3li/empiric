# Commands

A directory per command. `make` builds `<name>/` into `build/bin/<name>`.

| Command | What it does |
|---|---|
| [tfvfs](tfvfs/README.md) | mounts a graph as a file system |

## Rules

- A command has a `main.c`: `make` finds the commands by it. Other `.c` files of
  the directory are linked in too.
- A command reads its arguments and puts the modules together. What a second
  command could need goes to [src/lib/](../lib/README.md).
- Commands do not include code of each other.
- A library that only one command needs is named in the `Makefile`:

  ```make
  build/bin/tfvfs: LDLIBS += $(shell pkg-config --libs fuse3)
  ```

- A new command comes with a `README.md` and a row in the table above.
