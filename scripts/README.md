# scripts/

## Purpose

The tasks of development that take more than a line of the `Makefile`. The
`Makefile` is the entry point: a target prepares what a task needs, then runs
its script. A script is called directly only for its options, such as
`scripts/test.sh --jobs 1 fn`.

## Rules

- A script does one task, on what is already there. It prepares nothing, such
  as a build: it checks what it needs and, if that is missing, says which
  target makes it and exits with 2.
- A `Makefile` target runs every script. `tests/scripts-help.test.sh` checks
  this.
- The comment at the top is the only description of a script: a `usage:` line,
  then what it does, its options and what it needs. `--help` prints it.
- Options follow the rules of [src/cmd/](../src/cmd/README.md): a long name for
  each, a short alias only for one typed often. A wrong command line exits
  with 2.
- POSIX `sh` with `set -eu`. A script runs from any directory: it changes to
  the project root first, with `cd "$(dirname "$0")/.."`.
