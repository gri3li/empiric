# Contributing

This is the starting point for working on empiric itself; for using it, see
the [README](README.md). Each directory has its own rules in its `README.md`.

## Contents

- [Architecture](docs/architecture.md): the two sources of truth, the modules,
  the plan
- [Security](docs/security.md): the threat model and how to report a
  vulnerability
- [Commands](src/cmd/README.md): one directory per command
- [Packages](src/inner/README.md): the classes shared by the programs, and the
  rules for a class
- [Modules](src/lib/README.md): the older shared code, moving to packages
- [Tests](tests/README.md): one file per behavior
- [Scripts](scripts/README.md): tests, formatting, lint
- [Personal files](local/README.md): your own editors and scripts, not in git

The build, its files and its output are described in
[Install](docs/install.md#from-source).

## Environment

empiric needs Linux, for FUSE, and the dependencies listed in
[Install](docs/install.md#from-source). There are two ways to get them;
everything after that is the same.

### On Linux

Install the dependencies as [Install](docs/install.md#from-source) describes,
then the tools of development, `clang-format` and `clang-tidy`, into the same
`.venv/`, and activate it, so that the scripts find them:

```bash
.venv/bin/pip install --requirement requirements-dev.txt
. .venv/bin/activate
```

`requirements.system` lists the system packages, one per line, with no
comments. `requirements.txt` lists the Python packages that empiric needs to
build and run, and `requirements-dev.txt` adds the tools of development to
them. The `Dockerfile` installs all three.

### In Docker, on any system

The `dev` stage of the `Dockerfile` is an image with every dependency. Build
it, then start a container with the project in it:

```bash
docker build --tag empiric-dev --target dev .
docker run --rm --interactive --tty --init --name empiric-dev \
    --device /dev/fuse --cap-add SYS_ADMIN \
    --volume "$PWD:/workspace" \
    empiric-dev
```

- `--device /dev/fuse` and `--cap-add SYS_ADMIN` give FUSE its device and the
  right to mount. They weaken the isolation of the container: run only code
  you trust in it. See [Security](docs/security.md).
- `--init` reaps empiricd and TensorBoard when they end. They run in the
  background, so their parent exits first and they pass to PID 1; a shell as
  PID 1 would leave them as zombies for a while.
- `--volume "$PWD:/workspace"` puts the project at `/workspace`, the working
  directory of the image, whose `PATH` has `/workspace/build/bin`.
- `--rm` removes the container when its shell ends. What you build stays in
  the project, in `build/`.

The container runs as root, so on Linux what it makes in the project, such as
`build/`, belongs to root on the host. Run it as yourself instead:

```bash
docker run --rm --interactive --tty --init --name empiric-dev \
    --device /dev/fuse --cap-add SYS_ADMIN \
    --user "$(id -u):$(id -g)" --volume /etc/passwd:/etc/passwd:ro \
    --env HOME=/tmp \
    --volume "$PWD:/workspace" \
    empiric-dev
```

- `--user` runs it with your user and group IDs.
- `--volume /etc/passwd:/etc/passwd:ro` gives that ID its name:
  `fusermount3`, which mounts FUSE without root, refuses a user it cannot
  name.
- `--env HOME=/tmp` gives it a home, since yours is not in the container.

`--cap-add SYS_ADMIN` stays: `fusermount3` needs it to mount. `docker exec`
then enters as the same user. On macOS and Windows, Docker Desktop maps the
owner of the files already, and so do rootless Docker and Podman, so these
options are not needed there.

A mount is visible only inside its own container, so a second shell goes into
the running container rather than starting a new one:

```bash
docker exec --interactive --tty empiric-dev bash
```

To open TensorBoard from the host, add `--publish 127.0.0.1:6006:6006` to
`docker run`, then start a board with `--listen 0.0.0.0`: see
[Getting started](docs/getting-started.md#tensorboard).

For an environment of your own, such as an editor with your settings, build an
image `FROM empiric-dev` and keep it, with the script that runs it, in
[local/](local/README.md).

## Build

`make` lists the targets:

```bash
make build
```

The commands are built into `build/bin/`. In the container this directory is
in `PATH`, so `empiric` and the shebang of a node file run the latest build.
On Linux, run them by their path, add `build/bin/` to `PATH`, or install
them: see [Install](docs/install.md). Tests and `scripts/` always run
`build/bin/` by its path, never whatever is in `PATH`.

TensorFlow comes from its Python package: `make` symlinks `build/tensorflow`
to it, from the Python of `.venv/` if there is one, `python3` otherwise.
`PYTHON=` names another. `clangd` finds the TensorFlow headers after the first
`make build`.

## Checks

Build and run the tests:

```bash
make test
```

They run in parallel, one per CPU. `scripts/test.sh` runs them on the build
as it is, with options: `scripts/test.sh --jobs 1` runs them one by one, and
`scripts/test.sh mount-down fn` runs only the named ones.

Every change in behavior comes with a test for it: see [tests/](tests/README.md).
Before committing, run:

```bash
make check
```

It builds with warnings as errors (`WERROR=1`), then runs
`scripts/format.sh --check`, `scripts/lint.sh` and the tests.

## Code

Follow the existing code: C++20 without modules, 4-space indentation,
`PascalCase` for functions and types, `kName` for constants, `g_name` for
globals. Code lives in `namespace empiric`. In a class, private code is a
private member, with no unnamed namespace
([rules](src/inner/README.md#rules)); in the older
[src/lib/](src/lib/README.md) it goes in an unnamed namespace. A header starts with `#pragma once` right after its
leading comment, with no include guard. The build must produce no warnings.

Each program is `main.cc`, `handlers/`, with what it is called for, a command
or an operation of FUSE, and `inner/`, with the classes that do the work
([rules](src/cmd/README.md#rules)). They are put together differently:

- [empiric](src/cmd/empiric/README.md) is put together by includes. Each
  command is a header with one function, `main.cc` includes them all and builds
  the command tree, and the callback of a command creates the objects it needs.
- [empiricd](src/cmd/empiricd/README.md) is one long-running process. Its
  objects are created once by a shared dependency container, which gives each
  class what it depends on.

Write an option by its long name in the docs, scripts, comments, messages and
tests: `--mkdir`, not `-m`; `docker build --tag`, not `-t`. The exceptions are
the declaration of an option and `--help`, a counted flag such as `-v`, and
the standard Unix tools, such as `cp`, `grep` or `mkdir`, whose long names
exist only in GNU. See [src/cmd/](src/cmd/README.md).

Code layout is defined by `.clang-format`, and `make format` applies it, so
there is no other style to maintain by hand. `.clang-tidy` lists the checks
run by `make lint`, and each disabled check comes with its reason;
`scripts/lint.sh --fix` applies the fixes it can, and `scripts/lint.sh <file>`
checks one file. A warning that is wrong in a specific place is silenced on
that line with `// NOLINTNEXTLINE(<check>)` and an explanation. Both tools are
version 21, pinned in `requirements-dev.txt`; an editor with another version
may format differently. `make check` runs both before the tests.
