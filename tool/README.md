# Scripts

The tasks that are not a build. Run them from any directory.

| Script | Where to run | What it does |
|---|---|---|
| `deps.sh [system\|python]` | Debian or Ubuntu, without Docker | installs the dependencies; CLI11 must be 2.5 or newer, which Debian trixie has only in forky (see `Dockerfile`) |
| `shell.sh [command...]` | the host | builds the image `empiric-base`, the stage `dev` of `Dockerfile`, and opens a shell in its container, or runs a command there. A second call goes into the running container and sees its mounts |
| `start.sh [graph [dir [option...]]]` | the container or Linux | builds the commands and starts `empiricd` with `empiric mount start --mkdir`, which creates `dir`, `graph` at `dir` and the options of `mount start`, such as `--listen 127.0.0.1:2300 --log-level debug`: a copy of `example/mul.pbtxt` at `<dir>.pbtxt`, made anew, and `/tmp/vfs` by default. Changes are saved to `graph`. The log is `<dir>.log` |
| `stop.sh [dir]` | the container or Linux | `empiric mount stop`: stops `empiricd` and waits for its end |
| `dump.sh [dir]` | the container or Linux | prints a mounted tree as text, for `diff`: `/tmp/vfs` by default |
| `compare.sh [ref [graph...]]` | the container or Linux | compares the trees of the working copy and of `ref` (`HEAD`) on the graphs (`example/*`) |
| `test.sh [test...]` | the container or Linux | builds and runs the tests of [test/](../test/README.md), or the ones named, with the output of each that fails |
| `format.sh [--check]` | the container | formats `src/` with `clang-format` and `.clang-format`; `--check` only reports |
| `lint.sh [--fix] [file.cc...]` | the container | checks `src/` with `clang-tidy` and `.clang-tidy`, each warning once; `--fix` applies the fixes and formats |
| `check.sh` | the container | checks before a commit: no warnings, no errors of `clangd` in the changed files (if there is `clangd`), the code formatted, no warnings of `clang-tidy`, the tests of [test/](../test/README.md) pass |

## Rules

- POSIX `sh` with `set -eu`.
- The usage is in a comment at the top.
- A script that needs files of the project goes to its root first:
  `cd "$(dirname "$0")/.."`.
- A script that mounts for a check uses a port of its own, so it works next to
  `empiricd` of `start.sh` on 1561: `compare.sh` 2481 and 2482, the tests from
  2700.
- `shell.sh` takes `EMPIRIC_BUILD`, `EMPIRIC_IMAGE` and `EMPIRIC_RUN_ARGS` from a
  personal wrapper: see [local/](../local/README.md).
- Personal scripts go to [local/tool/](../local/README.md), which git ignores.
