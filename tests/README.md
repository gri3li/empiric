# tests/

## Purpose

Tests of the commands from the user's point of view: a mount, files, exit
codes. What one class does with its values, such as every form of an attribute, is
tested beside the class, in a [unit test](../src/README.md#a-unit-test): it is
quicker and takes more cases. So is what a command prints and changes, and a run of
a node. A test here is of what is real only outside of one program: a mount, a
process and its signals, the shell and the tools, a client of TensorFlow.

## Rules

- [scripts/test.sh](../scripts/README.md) `[test...]` runs every
  `tests/*.test.sh` on the commands of `build/bin/`, or only the named ones,
  such as `rm-used`, several at once: one per CPU by default, `--jobs <n>` to
  choose. It does not build: `make test` builds, then runs it, and
  `make check` runs it too. It needs Linux with FUSE, natively or in the
  container.
- Every `.sh` file at the top of this directory is a test, and nothing else
  is there:

  ```
  tests/
  ├── <area>-<what>.test.sh   the tests
  ├── lib/lib.sh              the helpers every test sources
  └── data/                   the graphs of the tests and a custom op
  ```
- Each test is atomic: one file, one behavior, named `<area>-<what>.test.sh`,
  such as `rm-used.test.sh`. The comment at its top says what it checks.
- A test sources the helpers with `. "$(dirname "$0")/lib/lib.sh"` and works
  in its own `$WORK` directory: `start [graph]` mounts a copy of a graph
  (`tests/data/mul.pbtxt` by default) on its own port, and everything,
  including the mount, is cleaned up at the end.
- A test checks results with the helpers from `lib/lib.sh`: `expect`,
  `expect_ok`, `expect_error <text>` (such as `Directory not empty`),
  `expect_note <text>` and `expect_log`.
  On failure it prints the reason and the empiricd log.
- `on_server <node...>` runs nodes of the mounted graph on its server, the way
  a TensorFlow client would, for example to set a variable.
- Tests run at the same time, so a test touches only what is its own: its
  `$WORK`, and the ports `$PORT` to `$((PORT + 9))`, a block of ten that
  `scripts/test.sh` gives each test. What the whole machine shows, such as
  `mount ls`, `board ls` or `/proc`, may have other tests in it: a test looks
  for its own lines, never compares the whole.
- A process that has ended may be a zombie for a moment, and `kill -0` still
  finds it: check that one has ended with `alive <pid>`.
- Write files with `put`, which works like `cp`: the shell does not report an
  error from `close()`, which is where a refused change shows up.
- A test for a fix must fail without the fix: verify this once by reverting
  the fix.
- Test graphs are in `data/`, each with a comment saying what it contains:
  `mul.pbtxt` (`y = x * w`, the default) and `square.pbtxt` (a function) are
  the basic ones, the others each cover one feature. A test never changes
  them: it works on a copy. They belong to the tests only: `docs/examples/`
  keeps its own copy of `mul.pbtxt`, so a change here never changes the
  example of the docs.
- A helper that more than one test needs goes in `lib/`, never in a test.
- POSIX `sh` with `set -eu`, like the scripts in `scripts/`.
