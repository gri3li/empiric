# src/cmd/

## Purpose

The commands of the project, a directory per command.

## Subfolders

- [empiric](empiric/README.md) — the client of a mount: the inputs of a node,
  and a run of a node.
- [empiricd](empiricd/README.md) — mounts a graph as a file system and serves it.

## Rules

- `make` builds `<name>/` into `build/bin/<name>`.
- A command has a `main.cc`: `make` finds the commands by it. Other `.cc` files
  of the directory are linked in too; `make` does not look into subfolders.
- Files of the command include each other by a relative path:
  `#include "../tree.h"`.
- A command reads its arguments and puts the modules together. What a second
  command could need goes to [src/lib/](../lib/README.md).
- `main()` is the router: the whole command line is parsed there, with
  [CLI11](https://github.com/CLIUtils/CLI11), and its errors become exit
  codes there. `--help` and `--version` exit 0, a wrong command line 2, with
  `<command>: <message>` on stderr. `--help` is laid out by
  [src/lib/cli11/](../lib/cli11/README.md), set on the root before the commands.
- A value of an option is checked in its callback (`add_option_function`),
  not by `check()`: CLI11 drops in silence a variable of the environment whose
  value fails a check, but reports a callback that throws.
- Commands do not include code of each other.
- A library that only one command needs is named in the `Makefile`:

  ```make
  build/bin/empiricd: LDLIBS += $(shell pkg-config --libs fuse3)
  ```

- A new command comes with a `README.md` and a line in Subfolders.
