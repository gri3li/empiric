# empiric

**empiric turns a TensorFlow graph into a file system** that you look into,
run and change by hand. Every node is a text file: explore the graph with
`ls`, `cat` and `grep`, edit it by writing files, and run any node like a
script. Every change is saved to the graph file at once.

## Contents

- [Getting started](docs/getting-started.md): a ten-minute tour that mounts a
  graph, looks into it, runs it and changes it
- [Install](docs/install.md): Docker, or a native build on Linux
- [Concepts](docs/concepts.md): the layout of a mount and what each file
  operation does
- [Command reference](docs/commands/README.md): every command and option of
  `empiric` and `empiricd`
- [Security](docs/security.md): the threat model and how to report a
  vulnerability

Want to change empiric itself? Start with [Contributing](CONTRIBUTING.md).

## Features

- **Nodes are files.** One protobuf text file per node, scopes as
  directories, functions in `library/`. Your usual tools and editor just work.
  → [Concepts](docs/concepts.md)
- **Edit in any order.** Change nodes one by one, though the graph is broken in
  between: a run needs only its own part to be right, and `empiric check` tells
  all that is wrong with the graph. `empiric node mk` and `ch` say at once what
  does not fit and suggest a fix. → [`empiric check`](docs/commands/check.md)
- **Any node runs like a script.** `./nodes/y.pbtxt --input x=3` runs it on
  the mount's TensorFlow server, with inputs and outputs as text, `.npy` or
  `.pb`. → [`node run`](docs/commands/node.md#node-run)
- **Big tensors as a few numbers.** `--stat` prints min, max, mean and NaN
  counts computed on the server. → [`--stat`](docs/commands/node.md#--stat)
- **Outputs checked against a reference.** `empiric tensor diff` compares two
  `.npy` or `.pb` files a column at a time, as `numpy.isclose`, and exits
  like `cmp`. → [`empiric tensor`](docs/commands/tensor.md)
- **Values live on the server.** Variables, tables and iterators appear in
  `resources/`: `cat` reads one, `rm` destroys it.
  → [Resources](docs/concepts.md#resources)
- **Refactoring.** Turn a scope into a function, or a `tf.while_loop` into a
  `While`, in one command. → [`empiric fn`](docs/commands/fn.md)
- **TensorBoard built in.** Start a board for a graph, find the first NaN with
  Debugger V2, or read the logged values without a browser.
  → [`empiric board`](docs/commands/board.md)

## Install

empiric runs on Linux (FUSE); on any system with Docker, one command opens a shell
with `empiric`, Python and TensorFlow, and the current directory at `/graphs`:

```bash
docker run --rm --interactive --tty --init --name empiric \
    --device /dev/fuse --cap-add SYS_ADMIN --security-opt apparmor=unconfined \
    --publish 127.0.0.1:6006:6006 \
    --volume "$PWD:/graphs" \
    ghcr.io/gri3li/empiric
```

Then, in the container, mount a small graph and look into it:

```bash
cp /usr/local/share/empiric/examples/mul.pbtxt /tmp/graph.pbtxt
empiric mount up --mkdir /tmp/graph.pbtxt /tmp/graph
ls /tmp/graph/nodes/
```

[Install](docs/install.md) explains the options and the native build.
Continue with [Getting started](docs/getting-started.md).

## Status

An early prototype, version 0.1. It works with TensorFlow 2.22 and is tested on
Debian 13. Commands, options and output may still change.

The TensorFlow server of a mount has no authentication and listens on
loopback only by default: read [Security](docs/security.md) before changing
that.

## License

[MIT](LICENSE)
