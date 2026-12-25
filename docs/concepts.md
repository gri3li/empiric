# Concepts

How a TensorFlow graph looks as a file system, and what file operations do
to it. For the design behind it, see [Architecture](architecture.md).

## Two kinds of data

empiric keeps two kinds of data apart:

- **The definition** — what to compute: nodes, their inputs and attributes,
  functions. It lives in the graph file (`.pbtxt` or `.pb`), and you edit it
  through files in `nodes/` and `library/`. Every change is saved to the graph
  file at once.
- **Resources** — what runs have created and the server holds now: variables,
  lookup tables, iterators. They live on the mount's TensorFlow server and are
  lost when it stops. You see them in `resources/`.

Editing the definition never touches a resource: `rm nodes/w.pbtxt` removes
the node, but the variable's value stays on the server; `rm resources/w`
destroys the value, but the node stays.

## The layout of a mount

For the graph `y = x * w` mounted at `/mnt/graph`:

```
/mnt/graph/
├── graph.pbtxt            the whole GraphDef, as text
├── nodes/
│   ├── x.pbtxt            one file per node
│   ├── w.pbtxt
│   ├── y.pbtxt
│   └── tmp/               temporary nodes, never saved
├── library/               functions
│   └── SquareOf/
│       ├── function.pbtxt its signature and outputs
│       └── nodes/         its body, one file per node
├── resources/             values on the server: variables, tables, iterators
└── .empiric/              information about the mount
    ├── server             grpc://127.0.0.1:1561
    ├── op-libraries       libraries of custom ops, one path a line
    └── logdir             /home/me/graph.events
```

The usual tools are enough to explore a graph: `ls`, `cat`, `grep`, `find`.
`cat nodes/*.pbtxt` is itself a valid graph.

## Nodes

A node is a file with its `NodeDef` in the protobuf text format, the same text
as its block in `graph.pbtxt`:

```
#!/usr/bin/env -S empiric node run

# y is x times the weight.
node {
  name: "y"
  op: "Mul"
  input: "x"
  input: "w"
  attr { key: "T" value { type: DT_FLOAT } }
}
```

- **The path is the name.** `nodes/layer/mul.pbtxt` is the node `layer/mul`.
  The `name:` field in a written file is ignored, so `cp x.pbtxt y.pbtxt`
  creates the node `y`.
- **A directory is a scope**, the way TensorBoard groups nodes. A node and a
  scope may share a name: `dense.pbtxt` and `dense/`.
- **The first line is a shebang**, so a node file is executable:
  `./nodes/y.pbtxt --input x=3` runs it. For the text format it is just a
  comment. See [`node run`](commands/node.md#node-run).
- **Comments are kept.** The `#` lines at the top of a node file (after the
  shebang) are the node's comment. It is stored in the graph as the `_comment`
  attribute, and in `graph.pbtxt` it appears as `#` lines right above
  `node {`. Other comments are lost: the text format has no place for them.
- **A node may be written in short form**, with just the fields:
  `echo 'op: "NoOp"' > nodes/z.pbtxt`. TensorFlow fills in the attributes it
  can infer (`T`, `N`) and the defaults, and the file reads back complete.

## Changing the graph

File operations change the graph. TensorFlow checks every change, and the
graph file is saved right after it:

| Operation | Effect |
|---|---|
| write `nodes/<name>.pbtxt` | add or replace the node, on `close()` |
| write `graph.pbtxt` | replace the whole graph |
| `rm` a node | remove it; refused while another node uses it |
| `mv` a node or a directory | rename it; the inputs of other nodes follow |
| `mkdir` in `nodes/` | create an empty scope |
| `rmdir` | remove an empty scope |
| `touch` a node | set its modification time |
| `mv` a [draft](#drafts) onto a node | write the node |

A refused change leaves the graph as it was. Because the check happens when
the file is closed, the error comes from `close()`, and **shells do not report
it**: `echo ... > nodes/y.pbtxt` says nothing when TensorFlow refuses the
node. `cp` and editors do report it, and the empiricd log always has
TensorFlow's message. Better still, use [`empiric node mk`](commands/node.md#node-mk)
and [`ch`](commands/node.md#node-ch): they check first and explain the reason.

**Editors.** Neovim works with its defaults, and so does `sed -i`, which
writes a [draft](#drafts) and renames it over the node. Vim needs
`set backupcopy=yes`. Tools that move the file aside before they write it do
not work.

**Times.** Each node has its own creation, modification and change times,
stored in the graph file. So `ls -lt`, `find -newer` and `make` see which
nodes changed. Rewriting a node with the same text keeps its times.

**Consistent reads.** A file opened for reading keeps the text it had at
`open()`, even if the graph changes while it is read.

## Custom ops

A graph may use ops that are not built into TensorFlow, such as those of
[binance-history-dataset](https://github.com/gri3li/binance-history-dataset).
They come in a library, a `.so` file as
`tf.load_op_library` takes it. Name it when you mount the graph, once for each
library:

```bash
empiric mount up --op-library ./binance_history_dataset.so graph.pbtxt /mnt/graph
```

The mount lists the libraries in `.empiric/op-libraries`, and every `empiric`
command on the mount loads them from there, so nothing else needs the option.
[`empiric op`](commands/op.md) needs no mount and takes `--op-library` itself.

A library must be built for the same TensorFlow version and machine as
empiric. It is not saved in the graph file: give `--op-library` at every mount.
Without it, a graph that uses its ops is mounted read-only.

## Drafts

A file in `nodes/`, or in the body of a function, whose name does not end in
`.pbtxt` is a draft: `sed -i` and editors write one beside a node. A draft is
not a node: it is not checked, not saved to the graph file, and it is gone at
the unmount. It holds up to 64 MiB.

`mv` of a draft onto a node writes the node, checked as any write. A refused
one fails and leaves both the node and the draft. Where a write gives `EINVAL`,
`mv` gets `EPERM`, and the empiricd log says why:

```bash
sed -i 's/op: "Mul"/op: "Add"/' nodes/y.pbtxt
```

A node cannot be renamed to a draft (`EPERM`): it would leave the graph, while
other nodes may take it as an input. So an editor must not move a file aside
before it saves it. A scope or a function with drafts cannot be removed. There
are no drafts beside `graph.pbtxt` and `function.pbtxt`.

## Temporary nodes

`nodes/tmp/` always exists. Nodes in it run like any other, live as long as
the mount, and are **never saved**, so the graph file in git stays clean while
you experiment. A temporary node may use any node; a node outside `tmp/` may
not use a temporary one. To keep a temporary node, `mv` it out of `tmp/`.

## Functions

A function is a directory in `library/`:

- `library/<f>/function.pbtxt` — its `FunctionDef` without the body: the
  signature and what each output returns;
- `library/<f>/nodes/` — its body, one file per node, written the same way
  as `nodes/`.

Inside a body, an input is `x` for an argument of the function, `mul:z:0` for
an output of the body node `mul`, and `^mul` for a control input. A node of
the graph calls a function by using its name as `op`, or by naming it in an
attribute, as the `body` of a `While` or the `f` of a `MapDataset` do. Both
are calls: `empiric fn` lists them, renames them with the function, and
keeps a function that has them from removal. A node that names a function
the library does not have is refused.

| Operation | Effect |
|---|---|
| `mkdir library/<f>` | create an empty function |
| write `function.pbtxt` | change its signature and outputs |
| write, `rm`, `mv` in `library/<f>/nodes/` | change its body |
| `mv library/<f> library/<g>` | rename it; its callers follow |
| `rmdir library/<f>` | remove it, once nothing calls it and its body is empty |

TensorFlow checks a function body only when it is called, so every change
also checks the function with a test call. [`empiric fn`](commands/fn.md)
does all of this with better errors, and can turn a scope or a
`tf.while_loop` into a function.

## Resources

`resources/` has a file for each variable, table and iterator the graph
declares (through a node with `shared_name`), in directories by scope. Each
`open` reads the current value from the server:

```bash
cat resources/dense/kernel      # a variable's value
cat resources/vocab             # a table, one "key<TAB>value" line per entry
rm resources/dense/kernel       # destroy the value; the node stays
```

| Kind | `cat` | `rm` |
|---|---|---|
| variable (`VarHandleOp`) | its value | destroys it |
| legacy variable (`VariableV2`) | its value | refused |
| table | its entries | destroys it |
| iterator | refused: reading would advance it | destroys it |

A resource with no value yet fails with `ENODATA`. To reset a variable whose
shape no longer matches its node: `rm resources/w`, then run its initializer.

## The server and runs

Each mount runs a TensorFlow server, at the address in `.empiric/server`
(`grpc://127.0.0.1:1561` by default). [`empiric node run`](commands/node.md#node-run)
reads `graph.pbtxt` once, opens its own session on that server and runs the
node there. Any other TensorFlow client can use the same server.

The server keeps resources between runs, so a variable assigned in one run is
there in the next, and an iterator continues where it stopped.

The server has no authentication: anyone who can reach it can run any op,
including file operations. It listens on loopback only by default; see
[Security](security.md).

## Logdir

Each graph has a TensorBoard logdir, `<graph>.events/`, next to the graph file:
`graph.pbtxt` has `graph.events/`. It belongs to the graph, not to the mount,
so it survives unmounting.

- empiricd writes the graph there on load and after each save (the Graphs
  tab);
- the graph's own summary ops write scalars, histograms and the rest;
- [`node run --debug`](commands/node.md#--debug) writes Debugger V2 dumps.

[`empiric board`](commands/board.md) starts TensorBoard on it, and
`empiric board inspect` reads it without a browser. Logs of empiricd and
TensorBoard go to `<graph>.logs/` next to it.

## One graph, one mount

A graph can be mounted only once at a time: two daemons would each save their
own copy and lose each other's edits. To work on a graph twice, copy the graph
file; the copy gets its own logdir.

A graph that TensorFlow rejects, for example one with an unknown op, is
mounted read-only, and empiricd logs why.
