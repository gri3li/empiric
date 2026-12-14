# test/

## Purpose

The tests of the commands, as a user sees them: a mount, files, exit codes.

## Rules

- [tool/test.sh](../tool/README.md) `[test...]` builds the commands and runs
  every `test/*.test.sh`, or the ones named, such as `rm-busy`. Run it in the
  container or on Linux; `tool/check.sh` runs it too.
- This directory has only what the tests are: the tests, `lib.sh` that they
  source, and `data/`.
- A test is atomic: one file, one behavior, named `<area>-<what>.test.sh`,
  such as `rm-busy.test.sh`. The comment at its top says what it checks.
- A test sources `lib.sh` and works in its own `$WORK`: `start [graph]` mounts
  a copy of a graph (`example/mul.pbtxt` by default) on its own port, and all
  of it goes at the end, the mount too.
- A test checks with the helpers of `lib.sh`: `expect`, `expect_ok`,
  `expect_error <text>` (such as `Device or resource busy`), `expect_log`. On a
  failure it prints why and the log of empiricd.
- `on_server <node...>` runs nodes of the graph of the mount on its server, as
  a client of TensorFlow does, such as to set a variable.
- A file is written with `put`, as `cp` does: a shell does not tell of an
  error of `close()`, where a refused change shows.
- A test of a fix fails without the fix: check it once by undoing the fix.
- The graphs of the tests are in `data/`, with a comment of what they have;
  the examples of `example/` serve too. A test never changes them: it works
  on a copy.
- POSIX `sh` with `set -eu`, as the scripts of `tool/`.
