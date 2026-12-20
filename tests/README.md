# tests/

## Purpose

Tests of the commands from the user's point of view: a mount, files, exit
codes.

## Rules

- [tool/test.sh](../tool/README.md) `[test...]` builds the commands and runs
  every `tests/*.test.sh`, or only the named ones, such as `rm-busy`. Run it in
  the container or on Linux; `tool/check.sh` runs it too.
- Every `.sh` file at the top of this directory is a test, and nothing else
  is there:

  ```
  tests/
  ├── <area>-<what>.test.sh   the tests
  ├── lib/lib.sh              the helpers every test sources
  └── data/                   the graphs of the tests
  ```
- Each test is atomic: one file, one behavior, named `<area>-<what>.test.sh`,
  such as `rm-busy.test.sh`. The comment at its top says what it checks.
- A test sources the helpers with `. "$(dirname "$0")/lib/lib.sh"` and works
  in its own `$WORK` directory: `start [graph]` mounts a copy of a graph
  (`tests/data/mul.pbtxt` by default) on its own port, and everything,
  including the mount, is cleaned up at the end.
- A test checks results with the helpers from `lib/lib.sh`: `expect`,
  `expect_ok`, `expect_error <text>` (such as `Device or resource busy`) and
  `expect_log`.
  On failure it prints the reason and the empiricd log.
- `on_server <node...>` runs nodes of the mounted graph on its server, the way
  a TensorFlow client would, for example to set a variable.
- Write files with `put`, which works like `cp`: the shell does not report an
  error from `close()`, which is where a refused change shows up.
- A test for a fix must fail without the fix: verify this once by reverting
  the fix.
- Test graphs are in `data/`, each with a comment saying what it contains:
  `mul.pbtxt` (`y = x * w`, the default) and `square.pbtxt` (a function) are
  the basic ones, the others each cover one feature. A test never changes
  them: it works on a copy. They belong to the tests only: `tool/data/` keeps
  its own copies, so a change here never changes what the scripts mount.
- A helper that more than one test needs goes in `lib/`, never in a test.
- POSIX `sh` with `set -eu`, like the scripts in `tool/`.
