# Install

empiric runs on **Linux only**, since it is built on FUSE. On macOS and
Windows, use Docker.

- [Docker](#docker) — any system with Docker
- [From source](#from-source) — Linux, natively

## Docker

A ready-to-use image is not published yet. Until it is, use the development
image, the `dev` stage of the `Dockerfile`, and build empiric in it:

```bash
git clone https://github.com/gri3li/empiric.git
cd empiric
docker build --tag empiric-dev --target dev .
docker run --rm --interactive --tty --init --name empiric-dev \
    --device /dev/fuse --cap-add SYS_ADMIN \
    --volume "$PWD:/workspace" \
    empiric-dev
```

Inside the container, `make build` builds the commands, and `build/bin/` is in
`PATH`, so `empiric` and node files work right away. See
[Getting started](getting-started.md).

- `--device /dev/fuse` and `--cap-add SYS_ADMIN` are what FUSE needs. They
  make the container no sandbox: see [Security](security.md).
- `--init` reaps empiricd and TensorBoard, which run in the background, when
  they end.
- `--volume "$PWD:/workspace"` puts the project in the container, so the build
  stays in `build/` after the container is gone.

A mount is visible only inside its container. For a second shell, go into the
running one:

```bash
docker exec --interactive --tty empiric-dev bash
```

## From source

### Requirements

- Debian 13 (trixie) or a similar distribution
- a C++20 compiler and `make`
- `libfuse3` and its headers (`libfuse3-dev` on Debian, `fuse3-devel` on
  Fedora)
- doctest (`doctest-dev`), for the unit tests only
- mold, if you like: it links in a second what takes ten
- CLI11 2.5 or newer (`libcli11-dev`; Debian trixie has only 2.4.1, so take it
  from forky, as the `Dockerfile` does)
- Python 3 with TensorFlow: empiric links against the C++ libraries of the
  `tensorflow` pip package

The exact package lists are in `requirements.system` (system packages) and
`requirements.txt` (Python packages). `requirements-dev.txt` adds the tools
for working on empiric, which you do not need to build and run it.

### Build

Install the system packages; on Debian:

```bash
sudo apt-get update
xargs -a requirements.system sudo apt-get install --no-install-recommends python3-venv
```

On Debian trixie, this installs CLI11 2.4.1, which is too old: take
`libcli11-dev` from forky, as the `Dockerfile` does. On another distribution,
install the same packages under their own names.

Then install TensorFlow and the other Python packages in a virtual
environment in `.venv/`:

```bash
python3 -m venv .venv
.venv/bin/pip install --requirement requirements.txt
```

Build; `make` takes TensorFlow from the Python of `.venv/`:

```bash
make build
```

The commands appear in `build/bin/`.

The build is defined by the `Makefile`; `make` alone lists its targets. The
compiler flags are in `compile_flags.txt`, one per line with no comments, and
`clangd` reads the same file. Everything the build makes goes to `build/`,
which git ignores: `make clean` removes it.

### Install

To `/usr/local/bin`:

```bash
sudo make install
```

Or, without `sudo`, to `~/.local/bin`, which must be in your `PATH`:

```bash
make install PREFIX=~/.local
```

`empiric` must be in `PATH` for node files to run through their shebang.

The commands use the TensorFlow of the Python they were built with, `.venv/`
here. They stop working if that environment is removed, and must be rebuilt
if it moves.

### Check

```bash
empiric --version
cp docs/examples/mul.pbtxt /tmp/graph.pbtxt
empiric mount up --mkdir /tmp/graph.pbtxt /tmp/graph
ls /tmp/graph/nodes
empiric mount down /tmp/graph
```

A mount edits its graph file in place and creates `<graph>.events/` and
`<graph>.logs/` next to it, so mount a copy rather than the example itself.

## Uninstall

In the project directory, with the `PREFIX` you installed with:

```bash
sudo make uninstall
make uninstall PREFIX=~/.local
```
