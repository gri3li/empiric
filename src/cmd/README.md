# src/cmd/

## Purpose

The project's commands, one directory per command.

## Subfolders

- [empiric](empiric/README.md) — the client: commands for node files
  (`node`), functions (`fn`), empiricd mounts (`mount`), TensorBoard boards
  (`board`) and the op reference (`op`).
- [empiricd](empiricd/README.md) — mounts a graph as a file system and serves it.

## Rules

The rules of the code are in [src/](../README.md); here are those of a program.

### Programs

- A program is a directory with a `main.cc`, which is how `make` finds it.
  `make` builds it into `build/bin/<name>` from the `.cc` files of the
  directory, of `inner/<package>/` and of `handlers/<group>/inner/`.
- A library that one program needs is listed for it in the `Makefile`:

  ```make
  $(BUILD)/bin/empiricd: LDLIBS += $(shell pkg-config --libs fuse3)
  ```

- A new program comes with a `README.md` and a line in Subfolders.

### Command line

- The command line is the only input. `main()` parses all of it with
  [CLI11](https://github.com/CLIUtils/CLI11); `--help`, laid out by
  [Formatter](../inner/cli11/formatter.h), and `--version` exit with 0, an
  invalid command line with 2 and an ERROR on stderr. A value is checked by a
  CLI11 `check()` or after parsing.
- A description of a command or an option is one line, from a capital letter,
  with no final period. A flag says what it does (`print this help and exit`), an option
  names its value (`the graph to mount: a .pbtxt or .pb file`). Arguments
  follow well-known tools: `empiricd source target`, as `mount`.
- An option has a long name, and a short alias if it is typed often:
  `-m,--mkdir`. Docs, comments, messages, scripts and tests use the long name.
  A counted flag is written short, `-vv`, and so are the options of the
  standard Unix tools, as POSIX defines them, and of programs that have short
  ones only.

### Messages

- Messages go through [Logger](../inner/log/logger.h) to stderr, with a
  level and a scope. Each `-v` shows one more level: errors always, then
  WARNING, INFO (what is being done) and DEBUG. A command sets the level right
  after parsing, before TensorFlow logs anything.
