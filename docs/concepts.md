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
├── nodes/
│   ├── x.pbtxt            one file per node
│   ├── w.pbtxt
│   └── y.pbtxt
├── library/               functions
│   └── SquareOf/
│       ├── function.pbtxt its signature and outputs
│       └── nodes/         its body, one file per node
├── resources/             values on the server: variables, tables, iterators
└── .empiric/              information about the mount
    ├── graph.pb           the whole GraphDef in the binary format, for programs
    ├── server             grpc://127.0.0.1:1561
    ├── logdir             /home/me/graph.events
    └── ops/               the ops a node may be of, one file per op
        └── tensorflow/
```

The usual tools are enough to explore a graph: `ls`, `cat`, `grep`, `find`.
`cat nodes/*.pbtxt` is itself a valid graph.

## Nodes

A node is a file with its `NodeDef` in the protobuf text format, the same text
as its block in the graph file:

```
#!/usr/bin/env -S empiric node run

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
- **Comments are not kept.** The graph has no place for them: the `#` lines of a
  written node are dropped, and those of a graph file are gone after its first
  change. What a function does is told by the `summary` and `description` of its
  signature, see [Functions](#functions).
- **A node may be written in short form**, with just the fields:
  `echo 'op: "NoOp"' > nodes/z.pbtxt`. TensorFlow fills in the attributes it
  can infer (`T`, `N`) and the defaults, and the file reads back complete.

## Changing the graph

File operations change the graph, and the graph file is saved right after each:

| Operation | Effect |
|---|---|
| write `nodes/<name>.pbtxt` | add or replace the node, on `close()` |
| `rm` a node | remove it; the nodes that use it keep the input |
| `mv` a node or a directory | rename it; the inputs of other nodes follow |
| `mkdir` in `nodes/` | create an empty scope |
| `rmdir` | remove an empty scope |
| `touch` a node | set its [time](#times), not saved |
| `mv` a [draft](#drafts) onto a node | write the node |
| `mv` a node to a [draft](#drafts) | take it out of the graph; the nodes that use it keep the input |

<a id="times"></a>**Times.** `ls -l` shows when a node was last changed, but only since the
mount: the times are in the memory of empiricd, not in the graph. A node not
changed yet has the time of the graph file. A node that is written, renamed, or
changed because its input was renamed has the time of that; so has one that
another program changed in the graph file. For the whole history, use `git log`
of the graph file.

**The graph may be broken.** What a node names need not be there, and types need
not fit: such a graph is saved as it is. So a type is changed through a chain of
nodes one by one, in any order, and a node may be written before its input. What
is needed is checked when it is needed: a [run](commands/node.md#node-run) checks
the part of the graph that it takes, and [`empiric check`](commands/check.md) the
whole graph. Check it before you commit the graph file to git or give it to
another program: a program that imports it whole needs all of it to be right.
There is no undo: git has the versions of the file.

**What is refused** is a change that no change of another node would mend: a text
that is not a node, a bad or taken name, an op or a function called as an op that
does not exist, an attribute that the op does not have, that is missing or has a
wrong value, a wrong number of inputs. Only the nodes that a change writes are
looked at. A refused change leaves the graph as it was. Because the check happens
when the file is closed, the error comes from `close()`, and **shells do not
report it**: `echo ... > nodes/y.pbtxt` says nothing when the node is refused.
`cp` and editors do report it, and the empiricd log always has the reason. Better
still, use [`empiric node mk`](commands/node.md#node-mk) and
[`ch`](commands/node.md#node-ch): they explain a refusal, and say what does not
fit in a node that they write.

**Attributes.** A written node gets the attributes that its inputs tell, such as
`T` and `N`, as soon as the inputs are there, and the defaults of its op. One that
is written stays: after a change of the type of `x`, change the `T` of the nodes
that take it.

**The type of a constant** is not changed as text. The value of a `Const` is in a
field of its type, `float_val` of a float, and TensorFlow would read the number
left there as a double 0. So `sed 's/DT_FLOAT/DT_DOUBLE/'` of one is refused, and
stops `sed` at that file. Change the constants first, with their values, and then
the rest:

```bash
empiric node ch nodes/w.pbtxt --attr dtype=double
sed -i 's/DT_FLOAT/DT_DOUBLE/' nodes/*.pbtxt
```

**Editors.** Neovim works with its defaults, and so does `sed -i`, which
writes a [draft](#drafts) and renames it over the node. A tool that moves the
file aside before it writes a new one works too: the node is a draft meanwhile,
out of the graph, and the new one gets a new creation time. In Vim
`set backupcopy=yes` avoids that.

**Times.** Each node has its own creation, modification and change times,
stored in the graph file. So `ls -lt`, `find -newer` and `make` see which
nodes changed. Rewriting a node with the same text keeps its times.

**Consistent reads.** A file opened for reading keeps the text it had at
`open()`, even if the graph changes while it is read.

## The ops

`.empiric/ops/` has every op that a node of the mount may be of, a directory per
library and a file per op:

```
.empiric/ops/
├── tensorflow/                    the ops of TensorFlow itself
│   ├── MatMul
│   └── ...
└── binance_history_dataset/       a library of custom ops, by the name of its file
    ├── .library                   its path
    └── BinanceHistoryDataset
```

A file has the text of [`empiric op show`](commands/op.md#op-show): the
signature, the kernels, the attributes and an `empiric node mk` command to copy.

```bash
cd /mnt/graph/.empiric/ops/tensorflow
ls | grep -i matmul            # find an op by name
cat MatMul                     # what it takes and gives
grep -lw '^kernels.*CPU' *     # the ops a server of empiricd can run
```

Internal ops, whose names start with `_`, such as `_Send`, are not there. The
files are read-only and stay the same as long as the graph is mounted.

## Custom ops

A graph may use ops that are not built into TensorFlow, such as those of
[binance-history-dataset](https://github.com/gri3li/binance-history-dataset).
They come in a library, a `.so` file as
`tf.load_op_library` takes it. Name it when you mount the graph, once for each
library:

```bash
empiric mount up --op-library ./binance_history_dataset.so graph.pbtxt /mnt/graph
```

The library is then a directory of [`.empiric/ops/`](#the-ops), and every `empiric`
command on the mount loads it from there, so nothing else needs the option.
[`empiric op`](commands/op.md) needs no mount and takes `--op-library` itself.

A library must be built for the same TensorFlow version and machine as
empiric. The names of the files must differ, without the extension, and none may be
`tensorflow`. A library is not saved in the graph file: give `--op-library` at every mount.
Without it, the nodes of its ops cannot be written or run, and
[`empiric check`](commands/check.md) lists them.

## Drafts

Beside a file that you can change you can also make a **draft**: any file whose
name is not of a node, in `nodes/`, in the body of a function, or beside
`function.pbtxt`. `sed -i` and editors write one there. Where nothing can be
changed, in the root, `library/`, `resources/` and `.empiric/`, there are none. A
draft is not a node: it is not checked, not saved to the graph file, and it is
gone at the unmount. It holds up to 64 MiB.

`mv` of a draft onto a node or onto `function.pbtxt` writes that file, checked as
any write. A refused one fails and leaves both the file and the draft. Where a
write gives `EINVAL`, `mv` gets `EPERM`, and the empiricd log says why:

```bash
sed -i 's/op: "Mul"/op: "Add"/' nodes/y.pbtxt
sed -i 's/DT_FLOAT/DT_DOUBLE/' library/SquareOf/function.pbtxt
```

`mv` of a node to a draft takes it out of the graph and of the graph file, and
the nodes that use it keep the input. **A draft is only in memory**: if nothing
puts the node back, it is gone at the unmount, so `mv y.pbtxt y.txt` is a way to
lose a node. `function.pbtxt` cannot be moved aside (`EPERM`), since a function
always has one, so for it Vim needs `set backupcopy=yes`. A scope or a function
with drafts cannot be removed.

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
are calls: `empiric fn show` lists them, `mv` renames them with the function, and
`empiric fn rm` keeps a function that has them, which `rmdir` does not. A function
called as an op has to be there before the node that calls it; one named in an
attribute may come later.

| Operation | Effect |
|---|---|
| `mkdir library/<f>` | create an empty function |
| write `function.pbtxt` | change its signature and outputs |
| write, `rm`, `mv` in `library/<f>/nodes/` | change its body |
| `mv library/<f> library/<g>` | rename it; its callers follow |
| `rmdir library/<f>` | remove it, once its body is empty; what calls it stays |

A body may be broken while it is changed, as the graph may.
[`empiric check`](commands/check.md) checks each function, those that nothing
calls too, with a test call. [`empiric fn`](commands/fn.md)
shows, makes, changes and removes functions, says what does not fit, and can turn
a scope or a `tf.while_loop` into a function.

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
reads the graph once, opens its own session on that server and runs the
node there. Any other TensorFlow client can use the same server, and read the
graph as it is now from `.empiric/graph.pb`, with `GraphDef.ParseFromString`. That
is a copy which cannot be written.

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

## The graph file

The whole graph as text is not in the mount: it is the file that was mounted,
`empiric mount ls` tells which. The graph file is the truth: a change of the mount is saved to it at once, and a
change of the file is in the mount at once. So `git checkout`, `git pull` or an
editor may change the file while it is mounted; there is no need to mount it
again. The next change of the mount is made to the graph that is in the file then,
so neither is lost, but for a change of the file in the very instant of a save.

While the file is not a graph, as with the marks of a conflict of git, the mount
shows the graph before that, and changes of the mount fail with `EIO`, since a
save would write over the file. The empiricd log says where the file is wrong. If
the file is gone, the mount stays as it is, and its next change makes the file
again.

## One graph, one mount

A graph can be mounted only once at a time: two daemons that save at the same
instant would lose each other's edits, and each has a server with values of its
own. To work on a graph twice, copy the graph
file; the copy gets its own logdir.

A graph that TensorFlow rejects, for example one with an unknown op, is mounted
like any other. One with two nodes of the same name, or a name that cannot be a
file, is not.
