# local/

## Purpose

A developer's personal files: scripts, editor and IDE images, and their
settings. Git tracks only this README; everything else here is yours.

## Rules

- Scripts go in `local/scripts/` and follow the rules of
  [scripts/](../scripts/README.md): they are run by path, such as
  `local/scripts/bench.sh`, and change to the project root with
  `cd "$(dirname "$0")/../.."`. A script that everyone needs moves to
  `scripts/`.
- A custom environment is a wrapper around `scripts/container.sh` in
  `local/scripts/`: it sets `EMPIRIC_BUILD` (a directory with a Dockerfile
  `FROM empiric-base`, the `dev` stage, which has `build/bin/` in `PATH`),
  `EMPIRIC_IMAGE` and `EMPIRIC_RUN_ARGS`, then runs
  `scripts/container.sh "$@"`.
- An image built by other means, such as the `initializeCommand` of a
  devcontainer, builds `empiric-base` with `--target dev`.
- Each editor or IDE image goes in its own directory, such as `local/nvim/`,
  with its Dockerfile.
- Files whose location a program decides stay where that program wants them:
  `.idea/`, `.claude/`, `.venv/`.
