# scripts/

## Purpose

The scripts that support working on empiric itself.

## Content

| Script | Where to run | What it does |
|---|---|---|
| `install-deps.sh` | Debian or Ubuntu, without Docker | installs the dependencies |
| `container.sh` | the host | opens a shell in the development container, or runs a command there |
| `mount-up.sh` | the container or Linux | mounts an example graph at `/tmp/vfs` |
| `mount-down.sh` | the container or Linux | unmounts what `mount-up.sh` mounted |
| `dump-tree.sh` | the container or Linux | prints a mounted tree as text |
| `compare-trees.sh` | the container or Linux | compares the trees a commit and the working copy mount |
| `test.sh` | the container or Linux | runs the [tests](../tests/README.md) |
| `format.sh` | the container | formats `src/` |
| `lint.sh` | the container | checks `src/` with `clang-tidy` |

`data/` has the graphs the scripts mount by default: `mul.pbtxt` (`y = x * w`),
the graph of `mount-up.sh` and of the docs, and `square.pbtxt` (a function),
which `compare-trees.sh` covers too. They are stubs of the scripts only: the
tests keep their own copies in [tests/data/](../tests/README.md).

## Rules

- POSIX `sh` with `set -eu`.
- A script is described only in its top comment, which starts with a `usage:`
  line and is printed by `--help`. `tests/scripts-help.test.sh` checks this.
- A script runs from any directory: one that needs project files changes to
  the project root first, `cd "$(dirname "$0")/.."`.
- A script that mounts a graph for a check uses its own port, so it can run
  alongside the `empiricd` of `mount-up.sh` on 1561: `compare-trees.sh` uses
  2481 and 2482, the tests use 2700 and up, ten ports per test.
- `container.sh` takes `EMPIRIC_BUILD`, `EMPIRIC_IMAGE` and `EMPIRIC_RUN_ARGS`
  from a personal wrapper: see [local/](../local/README.md).
- Personal scripts go in [local/scripts/](../local/README.md), which git
  ignores.
