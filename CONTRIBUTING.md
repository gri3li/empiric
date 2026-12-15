# Contributing

The entry point to the development of the project. The rules of a directory are
in its `README.md`.

## Where things are

| Path | What is there |
|---|---|
| [ARCHITECTURE.md](ARCHITECTURE.md) | the two sources of truth, the modules, the plan |
| [src/cmd/](src/cmd/README.md) | the commands, a directory per command |
| [src/lib/](src/lib/README.md) | the modules the commands share |
| [tool/](tool/README.md) | scripts: dependencies, mounting, a shell |
| [test/](test/README.md) | the tests, a file per behavior |
| `example/` | graphs to try |
| `Makefile` | the build |
| `compile_flags.txt` | the compiler flags, for `make` and `clangd` |
| `Dockerfile` | the image; its stage `dev`, `empiric-base`, is the one `tool/shell.sh` runs |
| [local/](local/README.md) | personal files, not in git |
| `build/` | what was built, not in git |

## Environment

FUSE exists on Linux only, so the code is built and run in a container:

```bash
tool/shell.sh
```

A second `tool/shell.sh` opens one more shell in the same container, which
sees its mounts. With a command it runs the command there and exits:
`tool/shell.sh make build`.

An environment of your own, such as an editor with your settings, is a
wrapper of `tool/shell.sh` in [local/](local/README.md).

TensorBoard, at http://localhost:6006 on the host:

```bash
EMPIRIC_RUN_ARGS="-p 127.0.0.1:6006:6006" tool/shell.sh tensorboard --logdir runs --host 0.0.0.0
```

Without Docker, on Debian 13 or a system close to it, install `make` first,
then the dependencies:

```bash
tool/deps.sh
```

`requirements.system` has the system packages, one per line, without comments;
`requirements.txt` has the Python ones, which go into `.venv/`.

## Build

`make` lists the targets:

```bash
make build
```

The commands appear in `build/bin/`. In the container it is in `PATH`, by the
stage `dev` of the `Dockerfile`, so `empiric` and the shebang of a node file run
what was built last. Without Docker, run them by their path, or install them:
see [Install](README.md#install). Tests and `tool/` run `build/bin/` by its
path, never what is in `PATH`. `compile_flags.txt` takes one flag per line,
without comments.

TensorFlow comes from its Python package: `make` links `build/tensorflow` to
it. `clangd` finds the headers of TensorFlow after the first `make build`.
Without Docker, name the Python of the package:

```bash
make build PYTHON=.venv/bin/python3
```

## Checks

The tests, in the container:

```bash
tool/test.sh
```

A change of behavior comes with a test of it: see [test/](test/README.md).
Before a commit, in the container of an image with `clangd`:

```bash
tool/check.sh
```

It builds without warnings, runs `clangd` on the changed files and the tests.
Whether the tree changed against a commit, `HEAD` by default:

```bash
tool/compare.sh
```

## Code

Follow the existing code: C++20 without its modules, 4 spaces, `PascalCase`
functions and types, `kName` constants, `g_name` globals. Modules are in
`namespace empiric`, the private code of a file in an unnamed namespace. A header
starts with `#pragma once` after its comment, with no include guard. A build
must give no warnings.

An option of our commands is named by its long name everywhere but in its
declaration and `--help`: `--mkdir`, not `-m`; see [src/cmd/](src/cmd/README.md).

The layout of the code is `.clang-format`'s: `tool/format.sh` applies it, so
there is no other style to keep by hand. `.clang-tidy` lists the checks of
`tool/lint.sh`, each off one with its reason; a warning that is right in its
place is silenced on its line with `// NOLINTNEXTLINE(<check>)` and why. Both
are of version 21, from `requirements.txt`: an editor with another version may
format otherwise. `tool/check.sh` runs both before the tests.

## Notes

- `tool/shell.sh` gives the container `/dev/fuse` and `SYS_ADMIN`, which weakens
  its isolation: run only your own code in it.
- A mount is seen inside its container only.
- Editors, IDEs and scripts of your own go in [local/](local/README.md), which
  git ignores but for its README.
