# src/lib/version/

## Purpose

The versions shown by `--version` of empiric and empiricd: TensorFlow's and
empiric's.

## Rules

- `Text()` returns one line for each, TensorFlow first: `tensorflow 2.22.0`,
  then `empiric 0.1.0`. Both commands share one version, so both print
  `empiric`, not their own names.
- The TensorFlow version is the one loaded at runtime, `TF_Version()`, not the
  one the code was built against: that is what actually runs.
- The empiric version comes from the `VERSION` file for now. The Makefile
  passes it as `EMPIRIC_VERSION` to `version.cc` only, so a new version
  rebuilds that one file and relinks the commands.
