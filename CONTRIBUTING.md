# Contributing

This is the starting point for working on empiric itself; for using it, see
the [README](README.md). Each directory has its own rules in its `README.md`.

## Contents

- [Architecture](docs/architecture.md): the two sources of truth, the flows,
  the plans
- [Security](docs/security.md): the threat model and how to report a
  vulnerability
- [Code](src/README.md): how the code is organized, its rules, how to add
- [Programs](src/cmd/README.md): `empiric`, `empiricd` and their command line
- [Packages](src/inner/README.md): the classes shared by the programs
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
    --device /dev/fuse --cap-add SYS_ADMIN --security-opt apparmor=unconfined \
    --volume "$PWD:/workspace" \
    empiric-dev
```

- `--device /dev/fuse` and `--cap-add SYS_ADMIN` give FUSE its device and the
  right to mount, and `--security-opt apparmor=unconfined` lifts the ban of
  mounts that Docker sets on a host with AppArmor, such as Ubuntu. They weaken
  the isolation of the container: run only code you trust in it. See
  [Security](docs/security.md).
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
    --device /dev/fuse --cap-add SYS_ADMIN --security-opt apparmor=unconfined \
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

`make build WERROR=1` turns warnings into errors. It builds into
`build/werror/`, apart from `build/`, so neither build makes the other start
anew. `EMPIRIC_BUILD=build/werror scripts/test.sh` tests its commands.

Most of the time of a build goes to the headers of TensorFlow, so g++ compiles
those of `src/pch.h` once, about 300 MB for each build. A source still includes all it
uses: `scripts/lint.sh` reads it without `src/pch.h` and finds what is missing.
A compiler takes up to 1 GB: where memory is short, as in Docker Desktop, use
`make build -j4`.

TensorFlow comes from its Python package: `make` symlinks `build/tensorflow`
to it, from the Python of `.venv/` if there is one, `python3` otherwise.
`PYTHON=` names another. `clangd` finds the TensorFlow headers after the first
`make build`.

## Checks

Build and run the tests:

```bash
make test
```

It runs the unit tests, the `*_test.cc` of `src/`, then those of `tests/`.
`make unit` runs the unit tests alone, in seconds: enough after most edits.

The tests of `tests/` run in parallel, one per CPU. `scripts/test.sh` runs them on the build
as it is, with options: `scripts/test.sh --jobs 1` runs them one by one, and
`scripts/test.sh mount-down fn` runs only the named ones.

Every change in behavior comes with a test for it: see
[tests/](tests/README.md) and [a unit test](src/README.md#a-unit-test).
Before committing, run:

```bash
make check
```

It is `make check-tests`, a build with warnings as errors (`WERROR=1`) and all the
tests on it, then `make check-code`: `scripts/format.sh --check` and `scripts/lint.sh`. The
commands in `build/bin/` stay as they are: `make build` renews them.

Some tests check the project rather than one behavior, so they fail until what
you added is complete:

- `Router: every command and option is in docs/commands/` of the unit tests, and
  `docs-commands` for empiricd;
- `Router: each description of a help is a sentence`: the form of `--help`;
- `scripts-help`: every script has `--help` and a target of the `Makefile`.

## Debugging

Run empiricd by hand to watch its log in the terminal: it stays in the
foreground until Ctrl-C. `-vv` shows what it does, `-vvv` every FUSE request
and the debug log of TensorFlow:

```bash
cp docs/examples/mul.pbtxt /tmp/mul.pbtxt
mkdir -p /tmp/graph
empiricd /tmp/mul.pbtxt /tmp/graph -vvv
```

The graph is a copy, as empiricd saves changes to its file and writes next to
it. A second shell works on the mount: see
[In Docker](#in-docker-on-any-system). A mount of `empiric mount up` writes to
`<graph>.logs/empiricd.log`; `--log-level debug` makes it say more. A test
that fails prints the log of its empiricd.

## Releases

`make image`, on a host with Docker, builds the image to publish and runs the
tests of `tests/` on the commands in it. It is two images:

- `empiric-base`, of `Dockerfile.base`: Python, TensorFlow and FUSE, nearly all of
  the size. Its tag is a hash of `Dockerfile.base` and `requirements.txt`, so it is
  built anew only when they change, and an update of empiric downloads only the commands.
  Fixes of Debian and Python come only with a new digest in `Dockerfile.base`.
- `empiric`, the stage `runtime` of the `Dockerfile`: the commands on top of it.

[build.yml](.github/workflows/build.yml) runs on x86_64 and ARM:

- a push to `main` or a pull request: `make check`, its two parts at once. Not when
  only the documentation changes, and a new push stops the check of the one before;
- a run by hand, *Run workflow* on the page Actions: this image too, built and tested
  but not published. Do it before a release that changes a Dockerfile;
- a tag `v<version>`: all of that, then it publishes `ghcr.io/gri3li/empiric` and makes
  the release on GitHub, if everything passes.

So to release, push a tag, and nothing else: the tag is the version, which `empiric -V`
prints, and any other build is `dev`. A version with a hyphen, such as `0.2.0-rc1`, is a
prerelease and not `latest`.

The notes of a release have its commits of the types `feat` and `fix`, and those with
`!`, which break something: write their summaries for who uses empiric. `make changes`
prints what the next release will have.

```bash
git tag v0.1.0
git push origin v0.1.0
```

## Commits

A commit message follows
[Conventional Commits](https://www.conventionalcommits.org/) without a scope,
`<type>: <summary>`: the summary in the imperative, from a small letter, with
no final period. The types are `feat`, `fix`, `refactor`, `docs`, `test`,
`build`, `ci`, `perf`, `style` and `chore`.

## Code

C++20 without modules, 4-space indentation, `PascalCase` for functions and
types, `kName` for constants, `g_name` for globals, all in
`namespace empiric`. A header starts with `#pragma once` after its leading
comment. The build produces no warnings.

The code is organized as [src/README.md](src/README.md) says.
[empiric](src/cmd/empiric/README.md) is put together by includes and the
callbacks of its commands; [empiricd](src/cmd/empiricd/README.md), one long
process, by a container of its objects.

Code layout is defined by `.clang-format`, and `make format` applies it, so
there is no other style to maintain by hand. `.clang-tidy` lists the checks
run by `make lint`, and each disabled check comes with its reason;
`scripts/lint.sh --fix` applies the fixes it can, and `scripts/lint.sh <file>`
checks one file. A warning that is wrong in a specific place is silenced on
that line with `// NOLINTNEXTLINE(<check>)` and an explanation.
Both tools are version 23, pinned in
`requirements-dev.txt`; an editor with another version may format differently.
`make check` runs both after the tests.
