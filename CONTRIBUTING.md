# Contributing

This is the starting point for working on the project. Each directory has its
own rules in its `README.md`.

## Where things are

| Path | What is there |
|---|---|
| [docs/](docs/commands/README.md) | the user documentation: getting started, install, concepts, the command reference |
| [ARCHITECTURE.md](ARCHITECTURE.md) | the two sources of truth, the modules, the plan |
| [src/cmd/](src/cmd/README.md) | the commands, one directory per command |
| [src/lib/](src/lib/README.md) | the modules shared by the commands |
| [tools/](tools/README.md) | scripts: dependencies, mounting, a shell |
| [tests/](tests/README.md) | the tests, one file per behavior |
| `Makefile` | the build |
| `compile_flags.txt` | the compiler flags, for `make` and `clangd` |
| `Dockerfile` | the image; its `dev` stage, `empiric-base`, is the one `tools/shell.sh` runs |
| [local/](local/README.md) | personal files, not in git |
| `build/` | build output, not in git |

## Environment

FUSE is available on Linux only, so the code is built and run in a container:

```bash
tools/shell.sh
```

Running `tools/shell.sh` again opens another shell in the same container, which
sees the same mounts. Given a command, it runs the command there and exits:
`tools/shell.sh make build`.

For a custom environment, such as an editor with your own settings, write a
wrapper around `tools/shell.sh` in [local/](local/README.md).

To run TensorBoard at http://localhost:6006 on the host:

```bash
EMPIRIC_RUN_ARGS="-p 127.0.0.1:6006:6006" tools/shell.sh tensorboard --logdir runs --host 0.0.0.0
```

Without Docker, on Debian 13 or a similar system, install `make` first, then
the dependencies:

```bash
tools/deps.sh
```

`requirements.system` lists the system packages, one per line, with no
comments; `requirements.txt` lists the Python packages, which are installed
into `.venv/`.

## Build

`make` lists the targets:

```bash
make build
```

The commands are built into `build/bin/`. In the container this directory is
in `PATH` (set by the `dev` stage of the `Dockerfile`), so `empiric` and the
shebang of a node file run the latest build. Without Docker, run them by their
path or install them: see [Install](docs/install.md). Tests and `tools/`
always run `build/bin/` by its path, never whatever is in `PATH`.
`compile_flags.txt` takes one flag per line, with no comments.

TensorFlow comes from its Python package: `make` symlinks `build/tensorflow`
to it. `clangd` finds the TensorFlow headers after the first `make build`.
Without Docker, pass the Python interpreter that has the package:

```bash
make build PYTHON=.venv/bin/python3
```

## Checks

Run the tests in the container:

```bash
tools/test.sh
```

They run in parallel, one per CPU; `tools/test.sh -j 1` runs them one by one,
and `tools/test.sh mount-down fn` runs only the named ones.

Every change in behavior comes with a test for it: see [tests/](tests/README.md).
Before committing, run this in a container whose image has `clangd`:

```bash
tools/check.sh
```

It checks that the build has no warnings, runs `clangd` on the changed files,
and runs the tests. To check whether the working copy mounts the graphs of
`tools/data/` as the same trees as a commit does (`HEAD` by default):

```bash
tools/compare.sh
```

## Code

Follow the existing code: C++20 without modules, 4-space indentation,
`PascalCase` for functions and types, `kName` for constants, `g_name` for
globals. Modules live in `namespace empiric`; code private to a file goes in
an unnamed namespace. A header starts with `#pragma once` right after its
leading comment, with no include guard. The build must produce no warnings.

Refer to an option of our commands by its long name everywhere except in its
declaration and in `--help`: `--mkdir`, not `-m`. See
[src/cmd/](src/cmd/README.md).

Code layout is defined by `.clang-format`, and `tools/format.sh` applies it, so
there is no other style to maintain by hand. `.clang-tidy` lists the checks run
by `tools/lint.sh`, and each disabled check comes with its reason. A warning
that is wrong in a specific place is silenced on that line with
`// NOLINTNEXTLINE(<check>)` and an explanation. Both tools are version 21,
pinned in `requirements.txt`; an editor with another version may format
differently. `tools/check.sh` runs both before the tests.

## Notes

- `tools/shell.sh` gives the container `/dev/fuse` and `SYS_ADMIN`, which weakens
  its isolation: run only code you trust in it. See [SECURITY.md](SECURITY.md).
- A mount is visible only inside its own container.
- Your own editors, IDEs and scripts go in [local/](local/README.md), which git
  ignores except for its README.
