# scripts/

## Purpose

The scripts that support working on empiric itself.

## Content

| Script | Where to run | What it does |
|---|---|---|
| `container.sh` | the host | opens a shell in the development container, or runs a command there |
| `test.sh` | the container or Linux | runs the [tests](../tests/README.md) |
| `format.sh` | the container | formats `src/` |
| `lint.sh` | the container | checks `src/` with `clang-tidy` |

## Rules

- POSIX `sh` with `set -eu`.
- A script is described only in its top comment, which starts with a `usage:`
  line and is printed by `--help`. `tests/scripts-help.test.sh` checks this.
- A script runs from any directory: one that needs project files changes to
  the project root first, `cd "$(dirname "$0")/.."`.
- The tests use ports 2700 and up, ten per test, so they run alongside a mount
  on the default port, 1561.
- `container.sh` takes `EMPIRIC_BUILD`, `EMPIRIC_IMAGE` and `EMPIRIC_RUN_ARGS`
  from a personal wrapper: see [local/](../local/README.md).
- Personal scripts go in [local/scripts/](../local/README.md), which git
  ignores.
