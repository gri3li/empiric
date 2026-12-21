# Scripts

Tasks other than the build. Each script can be run from any directory.

| Script | Where to run | What it does |
|---|---|---|
| `deps.sh [system\|python]` | Debian or Ubuntu, without Docker | installs the dependencies; CLI11 must be 2.5 or newer, which Debian trixie has only in forky (see `Dockerfile`) |
| `shell.sh [command...]` | the host | builds the `empiric-base` image (the `dev` stage of `Dockerfile`) and opens a shell in its container, or runs a command there. A second call enters the running container and sees its mounts |
| `start.sh [graph [dir [option...]]]` | the container or Linux | builds the commands and starts `empiricd` with `empiric mount up --mkdir`, which creates `dir`, mounting `graph` at `dir` with the given `mount up` options, such as `--listen 127.0.0.1:2300 --log-level debug`. By default `graph` is a fresh copy of `data/mul.pbtxt` at `<dir>.pbtxt`, and `dir` is `/tmp/vfs`. Changes are saved to `graph`. The log is `<dir>.log` |
| `stop.sh [dir]` | the container or Linux | runs `empiric mount down`: stops `empiricd` and waits for it to exit |
| `dump.sh [dir]` | the container or Linux | prints a mounted tree as text, for `diff`; `/tmp/vfs` by default |
| `compare.sh [ref [graph...]]` | the container or Linux | compares the trees that the working copy and `ref` (default `HEAD`) mount from the graphs (default `data/*`) |
| `test.sh [-j jobs] [test...]` | the container or Linux | builds and runs the tests in [tests/](../tests/README.md), or only the named ones, several at once (one per CPU by default; `-j 1` runs them one by one), and prints the output of each failed test |
| `format.sh [--check]` | the container | formats `src/` with `clang-format` and `.clang-format`; `--check` only reports |
| `lint.sh [--fix] [file.cc...]` | the container | checks `src/` with `clang-tidy` and `.clang-tidy`, reporting each warning once; `--fix` applies the fixes and formats the code |
| `check.sh` | the container | pre-commit checks: no compiler warnings, no `clangd` errors in the changed files (if `clangd` is installed), formatted code, no `clang-tidy` warnings, and passing tests in [tests/](../tests/README.md) |

## Rules

- POSIX `sh` with `set -eu`.
- Usage is described in a comment at the top.
- A script that needs project files changes to the project root first:
  `cd "$(dirname "$0")/.."`.
- A script that mounts a graph for a check uses its own port, so it can run
  alongside the `empiricd` of `start.sh` on 1561: `compare.sh` uses 2481 and
  2482, the tests use 2700 and up, ten ports per test.
- `shell.sh` takes `EMPIRIC_BUILD`, `EMPIRIC_IMAGE` and `EMPIRIC_RUN_ARGS` from
  a personal wrapper: see [local/](../local/README.md).
- Personal scripts go in [local/tools/](../local/README.md), which git ignores.
- `data/` has the graphs the scripts mount by default: `mul.pbtxt`
  (`y = x * w`), the graph of `start.sh` and of the docs, and `square.pbtxt`
  (a function), which `compare.sh` covers too. They are stubs of the scripts
  only: the tests keep their own copies in [tests/data/](../tests/README.md).
