# tools/

Tasks other than the build. Each script can be run from any directory, and
`--help` tells how to use it.

| Script | Where to run | What it does |
|---|---|---|
| `deps.sh` | Debian or Ubuntu, without Docker | installs the dependencies |
| `shell.sh` | the host | opens a shell in the development container, or runs a command there |
| `start.sh` | the container or Linux | mounts an example graph at `/tmp/vfs` |
| `stop.sh` | the container or Linux | stops what `start.sh` mounted |
| `dump.sh` | the container or Linux | prints a mounted tree as text |
| `compare.sh` | the container or Linux | compares the trees a commit and the working copy mount |
| `test.sh` | the container or Linux | runs the [tests](../tests/README.md) |
| `format.sh` | the container | formats `src/` |
| `lint.sh` | the container | checks `src/` with `clang-tidy` |
| `check.sh` | the container | runs every check before a commit |

## Rules

- POSIX `sh` with `set -eu`.
- The comment at the top describes the script: first a `usage:` line, then
  what it does, its arguments and where to run it. `-h` and `--help` print that
  comment, so it is the only description: this table only names the scripts.
  `tests/tools-help.test.sh` checks both.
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
