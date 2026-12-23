# src/cmd/

## Purpose

The project's commands, one directory per command.

## Subfolders

- [empiric](empiric/README.md) — the client: commands for node files
  (`node`), functions (`fn`), empiricd mounts (`mount`), TensorBoard boards
  (`board`) and the op reference (`op`).
- [empiricd](empiricd/README.md) — mounts a graph as a file system and serves it.

## Rules

### Layout

- A command is a directory with a `main.cc`, which is how `make` finds it, with
  `handlers/`, what the program is called for, and `inner/`, the classes that
  do the work. `make` builds it into `build/bin/<name>` from the `.cc` files of
  the directory, of `inner/<package>/` and of `handlers/<group>/inner/`.
- Files include each other by their path from `src/`. A class two commands need
  goes to [src/inner/](../inner/README.md).
- A library that one command needs is listed for it in the `Makefile`:

  ```make
  build/bin/empiricd: LDLIBS += $(shell pkg-config --libs fuse3)
  ```

- A new command comes with a `README.md` and a line in Subfolders.
- [Security](../../docs/security.md): the threat model and how to report a
  vulnerability.

### Command line

- The command line is the only input. `main()` parses all of it with
  [CLI11](https://github.com/CLIUtils/CLI11); `--help`, laid out by
  [src/lib/cli11/](../lib/cli11/README.md), and `--version` exit with 0, an
  invalid command line with 2 and an ERROR on stderr. A value is checked by a
  CLI11 `check()` or after parsing.
- Option descriptions are written as in `mount -h`: lowercase, with no final
  period. A flag says what it does (`print this help and exit`), an option
  names its value (`the graph to mount: a .pbtxt or .pb file`). Arguments
  follow well-known tools: `empiricd source target`, as `mount`.
- An option has a long name, and a short alias if it is typed often:
  `-m,--mkdir`. Docs, comments, messages, scripts and tests use the long name.
  A counted flag is written short, `-vv`, and so are the options of the
  standard Unix tools, as POSIX defines them, and of programs that have short
  ones only.

### Messages

- Messages go through [src/lib/log/](../lib/log/README.md) to stderr, with a
  level and a scope. Each `-v` shows one more level: errors always, then
  WARNING, INFO (what is being done) and DEBUG. A command sets the level right
  after parsing, before TensorFlow logs anything.
