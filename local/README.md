# local/

## Purpose

Personal files of a developer: scripts, images of editors and IDEs, their
settings. Git keeps only this README; everything else here is yours.

## Rules

- Scripts go to `local/tool/`, by the rules of [tool/](../tool/README.md):
  they run by their path, such as `local/tool/bench.sh`, and go to the root
  with `cd "$(dirname "$0")/../.."`. A script that everyone needs moves to
  `tool/`.
- An environment of your own is a wrapper of `tool/shell.sh` in `local/tool/`:
  it sets `EMPIRIC_BUILD` (a directory with a Dockerfile `FROM empiric-base`,
  the stage `dev`, which has `build/bin/` in `PATH`), `EMPIRIC_IMAGE` and
  `EMPIRIC_RUN_ARGS`, then runs `tool/shell.sh "$@"`.
- An image built by other means, such as `initializeCommand` of a
  devcontainer, builds `empiric-base` with `--target dev`.
- An image of an editor or IDE goes to its own directory, such as
  `local/nvim/`, with its Dockerfile.
- Files whose place a program decides stay where it wants them: `.idea/`,
  `.claude/`, `.venv/`.
