# Install

empiric runs on **Linux only**, since it is built on FUSE. On macOS and
Windows, use Docker.

- [Docker](#docker) — any system with Docker
- [From source](#from-source) — Linux, natively

## Docker

```bash
docker run --rm --interactive --tty --init --name empiric \
    --device /dev/fuse --cap-add SYS_ADMIN --security-opt apparmor=unconfined \
    --publish 127.0.0.1:6006:6006 \
    --volume "$PWD:/graphs" \
    ghcr.io/gri3li/empiric
```

It opens a shell in the container, with the current directory at `/graphs`. Mount
a graph of it, or an example of the image, `/usr/local/share/empiric/examples/`:

```bash
empiric mount up --mkdir /graphs/graph.pbtxt /mnt/graph
```

See [Getting started](getting-started.md).

- `--device /dev/fuse` and `--cap-add SYS_ADMIN` are what FUSE needs, and
  `--security-opt apparmor=unconfined` where the host has AppArmor, as Ubuntu and
  Debian do: its profile for Docker refuses every mount. Elsewhere it changes nothing.
  They make the container no sandbox: see [Security](security.md).
- `--init` reaps empiricd and TensorBoard, which run in the background, when
  they end.
- `--publish 127.0.0.1:6006:6006` is for TensorBoard: start it with
  `empiric board up --listen 0.0.0.0`.
- `--volume "$PWD:/graphs"` keeps the graph files, which empiricd saves after each
  change, after the container is gone. What is in `resources/` goes with it.

The image has no entrypoint, so any command can take the place of the shell:

```bash
docker run --rm ghcr.io/gri3li/empiric empiric op show Add
```

A mount is visible only inside its container. For a second shell, go into the
running one:

```bash
docker exec --interactive --tty empiric bash
```

### Versions

`ghcr.io/gri3li/empiric:0.1.0` is one version, `latest` the last one, both for
x86_64 and ARM. After the first download, a new version is one or two megabytes, as
long as TensorFlow and the system under it are the same.

The image has the TensorFlow of `requirements.txt`; its release and its label
`io.github.gri3li.empiric.tensorflow` name the version. A library of
[custom ops](concepts.md#custom-ops) must be built with exactly that version, and
not in this image, which has no compiler and no headers of TensorFlow.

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
  `tensorflow` pip package, or of `tensorflow-cpu` on x86_64. For a GPU, put
  `tensorflow` in its place in `requirements.txt`; empiric is not tested with it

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

The commands appear in `build/bin/`. `empiric --version` calls such a build `dev`: to
build a release under its own version, give it to each `make` here, `make install` too:
`make build VERSION=0.1.0`.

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

On x86_64, TensorFlow prints a note on oneDNN at each command. To stop it, set this
in the profile of your shell, as the Docker image does; `-v` of empiricd works as before:

```bash
export TF_CPP_MIN_LOG_LEVEL=1
```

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
