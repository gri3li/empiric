# src/cmd/

## Purpose

The project's commands, one directory per command.

## Subfolders

- [empiric](empiric/README.md) — the client: commands for node files
  (`node`), functions (`fn`), empiricd mounts (`mount`), TensorBoard boards
  (`board`) and the op reference (`op`).
- [empiricd](empiricd/README.md) — mounts a graph as a file system and serves it.

## Rules

- `make` builds `<name>/` into `build/bin/<name>`.
- A command has a `main.cc`: this is how `make` finds commands. It is laid out
  as `main.cc`, `handlers/`, what it is called for, and `inner/`, the classes
  that do the work. `make` links the `.cc` files of the directory, of
  `inner/<package>/` and of `handlers/<group>/inner/`, and no others.
- The files of a command include each other by their path from `src/`.
- A command parses its arguments and wires the modules together. Anything a
  second command might need goes in
  [src/inner/](../inner/README.md), as a class.
- `main()` is the router: the whole command line is parsed there with
  [CLI11](https://github.com/CLIUtils/CLI11), and parse errors become exit
  codes there. `--help` and `--version` exit with 0, an invalid command line
  with 2 and an ERROR log message on stderr. `--help` is laid out by
  [src/lib/cli11/](../lib/cli11/README.md), which is set on the root before the
  commands are added.
- Option descriptions share one style, as in `mount -h`: lowercase, with no
  final period. A flag says what it does (`print this help and exit`); an
  option names its value (`the graph to mount: a .pbtxt or .pb file`). Notes
  such as the default value are added by the formatter, and `--help` and
  `--version` come last. Arguments follow well-known tools where there are
  any: `empiricd source target`, like `mount source target`.
- Every option has a long name, and a short alias only if it is typed often:
  `-m,--mkdir`. Everything written about the commands refers to an option by
  its long name: the docs, comments, messages (`--mkdir creates it`), the
  scripts in `scripts/` and the tests. The short alias appears only where the
  option is declared and in `--help`, which lists both.
- A counted flag is the exception: `-v`, `-vv`, `-vvv` express a level by
  their count, which `--verbose --verbose` would not.
- Options of other programs are written by their long names where the program
  has them everywhere, as `docker run --volume` or `pip install --requirement`.
  The standard Unix tools are the exception: their options are used as POSIX
  defines them, `mkdir -p`, `ls -A`, since a GNU-only long option would not
  work with BusyBox or on macOS. So is a program with short options only, such
  as `fusermount3 -u`.
- No environment variables: the command line is the only input, so a variable
  left set never changes what runs. A value is validated by a CLI11 `check()`,
  or after parsing, as `--listen` is.
- Messages go through [src/lib/log/](../lib/log/README.md) to stderr, with a
  level and a scope: the command (`EMPIRICD`, `EMPIRIC`), `TENSORFLOW`,
  `GRPC`, `FUSE`. empiricd, being a daemon, writes
  `<time> [<pid>] <LEVEL> <SCOPE> <message>` in columns; empiric, being a
  command-line tool, writes `<SCOPE>: <message>`, or
  `<SCOPE> <LEVEL>: <message>` for an error or a warning. Each `-v` shows one
  more level, the same for every scope: without it FATAL and ERROR, `-v` adds
  WARNING, `-vv` INFO (what is being done), `-vvv` DEBUG (in empiricd, every
  FUSE request and TensorFlow's VLOG). Errors are always printed in full. A
  command sets the level right after parsing, before TensorFlow logs
  anything.
- Commands do not include each other's code.
- A library needed by only one command is listed for that command in the
  `Makefile`:

  ```make
  build/bin/empiricd: LDLIBS += $(shell pkg-config --libs fuse3)
  ```

- A new command comes with a `README.md` and a line in Subfolders.
