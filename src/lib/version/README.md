# src/lib/version/

## Purpose

The versions for `--version` of empiric and empiricd: of TensorFlow and of empiric.

## Rules

- `Text()` gives one line each, TensorFlow first: `tensorflow 2.22.0`, then
  `empiric 0.1.0`. Both commands are of one version, so both print `empiric`,
  not their own names.
- The version of TensorFlow is the one loaded now, `TF_Version()`, not the
  one the code was built with: it is what runs.
- The version of empiric is in the file `VERSION` for now. The Makefile passes
  it as `EMPIRIC_VERSION` to `version.cc` only, so a new one rebuilds that file
  and relinks the commands.
