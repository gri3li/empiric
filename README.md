# empiric

**A TensorFlow graph as a file system: look into it, run it and change it by
hand.**

empiric mounts a TensorFlow `GraphDef` as a directory tree, where every node
is a text file. You explore a graph with `ls`, `cat` and `grep`, edit it by
writing files, and run any node like a script. TensorFlow checks every change,
and the graph file is saved at once.

The name comes from the empirical way to work with a model: by looking and
trying, not only by reading the code that built it.

```bash
$ ls nodes/
tmp  w.pbtxt  x.pbtxt  y.pbtxt

$ cat nodes/y.pbtxt
#!/usr/bin/env -S empiric node run

node {
  name: "y"
  op: "Mul"
  input: "x"
  input: "w"
  attr { key: "T" value { type: DT_FLOAT } }
}

$ ./nodes/y.pbtxt --input x=3
6

$ echo 'op: "AddN" input: "y" input: "w"' > nodes/z.pbtxt
$ ./nodes/z.pbtxt --input x=3
8
```

## Features

- **Nodes are files.** One protobuf text file per node, scopes as
  directories, functions in `library/`. Your usual tools and editor just work.
  → [Concepts](docs/concepts.md)
- **Every edit is checked.** TensorFlow validates each change before it is
  saved; `empiric node mk` and `ch` explain a refusal and suggest a fix.
  → [`empiric node`](docs/commands/node.md)
- **Any node runs like a script.** `./nodes/y.pbtxt --input x=3` runs it on
  the mount's TensorFlow server, with inputs and outputs as text, `.npy` or
  `.pb`. → [`node run`](docs/commands/node.md#node-run)
- **Big tensors as a few numbers.** `--stat` prints min, max, mean and NaN
  counts computed on the server. → [`--stat`](docs/commands/node.md#--stat)
- **Values live on the server.** Variables, tables and iterators appear in
  `resources/`: `cat` reads one, `rm` destroys it.
  → [Resources](docs/concepts.md#resources)
- **Refactoring.** Turn a scope into a function, or a `tf.while_loop` into a
  `While`, in one command. → [`empiric fn`](docs/commands/fn.md)
- **Safe experiments.** Nodes in `nodes/tmp/` run like any other but are
  never saved. → [Temporary nodes](docs/concepts.md#temporary-nodes)
- **TensorBoard built in.** Start a board for a graph, find the first NaN with
  Debugger V2, or read the logged values without a browser.
  → [`empiric board`](docs/commands/board.md)

## Quick start

empiric runs on Linux (FUSE); on macOS and Windows, use Docker:

```bash
git clone https://github.com/<owner>/empiric.git
cd empiric
docker build --tag empiric-dev --target dev .
docker run --rm --interactive --tty --init --name empiric-dev \
    --device /dev/fuse --cap-add SYS_ADMIN --volume "$PWD:/workspace" \
    empiric-dev
make build                      # in the container
cp docs/examples/mul.pbtxt /tmp/graph.pbtxt
empiric mount up --mkdir /tmp/graph.pbtxt /tmp/graph
ls /tmp/graph/nodes/
```

Continue with [Getting started](docs/getting-started.md).

## Documentation

| | |
|---|---|
| [Getting started](docs/getting-started.md) | A ten-minute tour: mount, look, run, change. |
| [Install](docs/install.md) | Docker, or a native build on Linux. |
| [Concepts](docs/concepts.md) | The layout of a mount and what each file operation does. |
| [Command reference](docs/commands/README.md) | Every command and option of `empiric` and `empiricd`. |
| [Architecture](docs/architecture.md) | How empiric works inside, and why. |
| [Contributing](CONTRIBUTING.md) | Building, testing and code style. |
| [Security](docs/security.md) | The threat model, and how to report a vulnerability. |

## Status

An early prototype, version 0.1. It works with TensorFlow 2.22 and is tested on
Debian 13. Commands, options and output may still change.

The TensorFlow server of a mount has no authentication and listens on
loopback only by default: read [Security](docs/security.md) before changing
that.

## License

[MIT](LICENSE)
