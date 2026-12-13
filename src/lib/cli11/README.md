# src/lib/cli11/

## Purpose

The implementation of [CLI11](https://github.com/CLIUtils/CLI11), compiled
once, so that a file with `#include <CLI/CLI.hpp>` builds fast.

## Rules

- `compile_flags.txt` defines `CLI11_COMPILE`: `<CLI/CLI.hpp>` gives only the
  declarations, and `cli11.cc` has the definitions, from the `impl/*_inl.hpp`
  of `libcli11-dev`. A command that uses CLI11 gets them from `libtf.a`.
- A file with CLI11 compiles in about 2 s instead of 12; `cli11.cc` itself in
  about 8, once.
- Nothing of ours is here: a new version of CLI11 with a new `impl/` file is a
  new line in `cli11.cc`.
