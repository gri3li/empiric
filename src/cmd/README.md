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
  an ERROR of the log on stderr. `--help` is laid out by
  [src/lib/cli11/](../lib/cli11/README.md), set on the root before the commands.
- The descriptions of options are in one style, as in `mount -h`: from a
  small letter, with no period; a flag says what it does (`print this help and
  exit`), an option names its value (`the graph to mount: a .pbtxt or .pb file`).
  The notes, such as the default, are the formatter's, and `-h` and
  `--version` come last. Arguments follow known tools where there are some:
  `empiricd source target`, as `mount source target`.
- No variables of the environment: the command line is all there is, so a
  variable left set never changes what runs. A value is checked by `check()`
  of CLI11, or after parsing, as `--listen` is.
- Messages are of [src/lib/log/](../lib/log/README.md), on stderr, with a
  level and a scope: the command (`EMPIRICD`, `EMPIRIC`), `TENSORFLOW`, `GRPC`,
  `FUSE`. empiricd, a daemon, writes `<time> <LEVEL> <SCOPE> <message>` in
  columns; empiric, a command line, `<SCOPE>: <message>`, or `<SCOPE> <LEVEL>:
  <message>` for an error or a warning. Each `-v` shows one more level, the same for every scope: without it
  FATAL and ERROR, `-v` WARNING, `-vv` INFO (what is done), `-vvv` DEBUG (in
  empiricd every request of FUSE, and VLOG of TensorFlow). Errors are printed whole. A command sets the level right
  after parsing, before TensorFlow logs anything.
- Commands do not include code of each other.
- A library that only one command needs is named in the `Makefile`:

  ```make
  build/bin/empiricd: LDLIBS += $(shell pkg-config --libs fuse3)
  ```

- A new command comes with a `README.md` and a line in Subfolders.
