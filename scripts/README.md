# scripts/

## Purpose

The scripts that support working on empiric itself.

## Content

| Script | Needs | What it does |
|---|---|---|
| `test.sh` | Linux with FUSE, the build dependencies | runs the [tests](../tests/README.md) |
| `format.sh` | `clang-format` 21 | formats `src/` |
| `lint.sh` | `clang-tidy` 21 | checks `src/` with `clang-tidy` |

## Rules

- POSIX `sh` with `set -eu`.
- A script is described only in its top comment, which starts with a `usage:`
  line and is printed by `--help`. `tests/scripts-help.test.sh` checks this.
- A script runs from any directory: one that needs project files changes to
  the project root first, `cd "$(dirname "$0")/.."`.
- The tests use ports 2700 and up, ten per test, so they run alongside a mount
  on the default port, 1561.
- Personal scripts go in [local/scripts/](../local/README.md), which git
  ignores.
