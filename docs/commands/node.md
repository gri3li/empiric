# empiric node

Work with the node files of a mount, such as `nodes/y.pbtxt`.

- [`node show`](#node-show) — a node with its inputs, consumers and feeds
- [`node mk`](#node-mk) — create a node from its op, inputs and attributes
- [`node ch`](#node-ch) — change some fields of a node
- [`node rm`](#node-rm) — remove nodes, or explain why they are still in use
- [`node run`](#node-run) — run a node on the server and print its outputs

`show`, `mk`, `ch` and `rm` are also available at the root: `empiric show` is
`empiric node show`.

There is no `node cat` or `node ls`: files do that already. `cat
nodes/y.pbtxt` prints a node, `ls` and `find` list nodes and scopes, and
`grep -rl 'op: "Placeholder"' nodes/` finds the nodes of an op. See
[Concepts](../concepts.md) for the layout of a mount.

All commands also accept a node of a function body,
`library/<f>/nodes/<name>.pbtxt`, except `run`. See
[Nodes in a function body](#nodes-in-a-function-body).

## node show

```
empiric node show [-L <n> | -R] [--inputs] [--consumers] [--feeds]
                  [-i <name>[=<value>]]... [-o <field>]... <node>...
```

Prints a node and the nodes around it, all from one version of the graph.

```
$ empiric node show nodes/y.pbtxt
name    y
op      Mul
type    float
shape   -
device  -
comment -

inputs
├─ nodes/x.pbtxt  Placeholder float
└─ nodes/w.pbtxt  Const float

consumers
-

feeds
└─ nodes/x.pbtxt  Placeholder float
```

First come the node's fields, then three sections, each drawn as a tree with
the op, type and shape of every node:

- **inputs** — the nodes it takes as input;
- **consumers** — the nodes that take it as input, control inputs included;
- **feeds** — the placeholders that need a value to run it.

`-` means none. An input that names no node of the graph is shown as `no such
node`. Several nodes are separated by a blank line.

| Field | Meaning |
|---|---|
| `name` | the node's name in the graph, such as `layer/mul` |
| `op` | its op, or the function it calls |
| `type` | the type of output 0, from the op's signature: what no file tells |
| `shape` | its `shape` attribute, such as `[? 3]`; shapes are not inferred |
| `device` | its device, if set |
| `file` | the path of its file (only with `-o`: in the block it is the path you gave) |
| `comment` | its comment, the `#` lines at the top of its file |

| Option | Meaning |
|---|---|
| `-L, --level <n>` | Show `n` levels of inputs and consumers (default 1). A node with more levels below ends in `…`. |
| `-R, --recursive` | Show all levels. |
| `--inputs`, `--consumers`, `--feeds` | Show only these sections, without the fields. |
| `-i, --input <name>[=<value>]` | Treat this output as already having a value, as `--input` of `node run` does: it is shown as `(fed)` and not walked through. |
| `-o, --field <field>` | Print only these fields, tab-separated, one line per node. With a section option, one line per node of that section. |

The sections are graphs, not trees: a node already shown appears as
`nodes/x.pbtxt (↑)` and is not expanded again. An input from a non-first
output is shown as `nodes/x.pbtxt:1`, and a control input as
`^nodes/x.pbtxt`. `feeds` always walks all inputs, whatever `--level` says; a
`PlaceholderWithDefault` needs no value.

`--field comment` prints only the first line of the comment, so each node stays
on one line.

Examples:

```bash
# the text of every node y depends on
cat $(empiric node show --recursive --inputs --field file nodes/y.pbtxt)

# a table of all nodes with their output types
empiric node show --field file,op,type,shape $(find nodes -name '*.pbtxt')

# what still needs a value once x is fed
empiric node show --feeds --input x nodes/y.pbtxt
```

## node mk

```
empiric node mk <node> <op> [-i <input>]... [-a <name=value>]... [-d <device>]
                [-c <line>]... [-n] [-m]
```

Creates a node file without writing its text by hand. The node is written as
TensorFlow completes it, with the attributes it infers, such as `T` and `N` of
`AddN`. The node is checked first. If it is wrong in itself, such as in an
attribute or in the number of its inputs, `mk` explains that and writes nothing.
If it only does not fit other nodes, `mk` writes it and says so in a note, since a
change of another node may mend that:

```
empiric note: z: no node later
```

The check is of the node, of what it needs and of the nodes that take it. What
is broken elsewhere in the graph does not matter: [`empiric check`](check.md)
tells it.

| Option | Meaning |
|---|---|
| `<node>` | The file to create, such as `nodes/z.pbtxt` or `library/f/nodes/z.pbtxt`. The path is the node's name. |
| `<op>` | Its op, such as `AddN`, or a function of the graph, such as `SquareOf`. |
| `-i, --input <input>` | An input, in order: `x`, `x:1` for another output, `^x` for a control input. |
| `-a, --attr <name=value>` | An attribute; see [Attribute values](#attribute-values). |
| `-d, --device <device>` | The node's device. |
| `-c, --comment <line>` | A line of the node's comment; repeat for more lines, `''` for an empty one. |
| `-n, --dry-run` | Check the node and print its text; write nothing. |
| `-m, --mkdir` | Create missing scopes, like `mkdir -p`. |

```bash
empiric node mk nodes/z.pbtxt AddN --input y --input w --comment 'z is y plus w.'
empiric node mk nodes/c.pbtxt Const --attr 'value=[1 2]'
empiric node mk --mkdir nodes/layer/relu.pbtxt Relu --input y
```

`mk` never replaces an existing node. A missing scope is an error unless
`--mkdir` is given; scopes are created only after the check passes.

**Helpful errors.** An unknown op lists similar ones:

```
empiric error: no op matmul in TensorFlow
hint: did you mean MatMul?
```

Inputs of different types are reported by name, with a fix:

```
empiric note: m: inputs disagree on T: p is float, c is int32
hint: empiric node ch nodes/c.pbtxt --attr dtype=float
```

**Guessed types.** A tensor without a `dtype` gets its type from the text, as
in Python: `[1 2]` is int32. In a float graph this is a common trap, so `mk`
warns and still creates the node:

```
empiric note: c is int32, guessed from the value
hint: --attr dtype=float makes it float
```

## node ch

```
empiric node ch <node> [-i <n=input>]... [--add-input <input>]... [--rm-input <n>]...
                [-a <name=value>]... [--rm-attr <name>]... [-d <device>]
                [-c <line>... | --rm-comment] [-n]
```

Changes some fields of a node file and keeps everything else, including its
comment. The result is checked like `mk`, and a note names the nodes that take
this one and that the change breaks:

```
empiric note: nodes/y.pbtxt: takes x as float, it is double
```

| Option | Meaning |
|---|---|
| `-i, --input <n=input>` | Replace input `n` (0 is the first): `1=z`. |
| `--add-input <input>` | Add an input at the end: `x`, `x:1` or `^x`. |
| `--rm-input <n>` | Remove input `n`. |
| `-a, --attr <name=value>` | Set an attribute, as `mk` reads it. |
| `--rm-attr <name>` | Remove an attribute, returning it to its default. |
| `-d, --device <device>` | Set the device; `''` for none. |
| `-c, --comment <line>` | Replace the comment, one line per `-c`. |
| `--rm-comment` | Remove the comment. |
| `-n, --dry-run` | Check the change and print the node; write nothing. |

Input changes apply in this order: `--input` (by the indexes before the
change), then `--rm-input`, then `--add-input`. Changing the inputs drops the
attributes TensorFlow infers from them, such as `T` and `N`, so they are
inferred again: `--add-input` on a two-input `AddN` makes `N` 3.

`--attr dtype=float` on a `Const` converts its value too, and refuses a value
the new type cannot hold, such as 1.5 as int32.

`ch` cannot change a node's op: use `rm`, then `mk`.

```bash
empiric node ch nodes/y.pbtxt --input 1=z
empiric node ch nodes/w.pbtxt --attr value=5
empiric node ch nodes/w.pbtxt --comment 'w is the weight.'
```

## node rm

```
empiric node rm [-r] [-n] <node>...
```

Removes node files. A plain `rm` removes a node that others use, and leaves them
with an input of no node. `node rm` is careful: it lists the nodes that
refer to it through an input, a control input or a colocation, and removes
nothing:

```
$ empiric node rm nodes/x.pbtxt
empiric error: nodes/x.pbtxt: an input of other nodes, which stay:
  nodes/y.pbtxt
hint: --recursive removes them too; empiric node ch changes their inputs
```

| Option | Meaning |
|---|---|
| `-r, --recursive` | Also remove the nodes that use them, and the nodes that use those, each after its users. |
| `-n, --dry-run` | Print the files it would remove, in order; remove nothing. |

Nodes named together are removed together, so two nodes that only use each
other can be removed in one command.

## node run

```
empiric node run <node> [-i <name>=<value>]... [-o <name>[=@<file>]]...
                 [--debug[=<mode>]] [--stat[=<mode>]]
```

Runs a node on the mount's TensorFlow server and prints its outputs. A node
file is executable, so it can also be run directly:

```bash
./nodes/y.pbtxt --input x=3
# is the same as
empiric node run nodes/y.pbtxt --input x=3
```

This works through its first line, `#!/usr/bin/env -S empiric node run`, so
`empiric` must be in `PATH`.

Each run reads the graph once and opens its own session on the server: a
change to the graph during the run does not affect it. Variables, tables and
iterators live on the server, so they keep their state between runs.

A run takes only the part of the graph it needs: the node, the nodes of
`--input` and `--output`, everything these take, and the functions they call. So
a broken node elsewhere does not stop it. When the part itself is broken, the
run fails, and the error says what is wrong:

```
empiric error: the graph: Node 'y': Unknown input node 'gone'
```

[`empiric check`](check.md) tells all that is wrong with a graph.

| Option | Meaning |
|---|---|
| `-i, --input <name>=<value>` | A value for an output, usually a placeholder. |
| `-o, --output <name>[=@<file>]` | Also print this output; or write it to a file. |
| `--debug[=<mode>]` | Write a summary of every tensor for TensorBoard's Debugger V2. |
| `--stat[=<mode>]` | Print a summary of each output instead of its value. |

**Names** are written like `NodeDef` inputs: `x` is all outputs of `x`, `x:1`
is one output, and `^x` runs `x` and prints nothing. A single output is
printed as just its value; several as `<name>:<n> = <value>`.

**Input values** are text: `x=3`, `x=1,2,3`, `x='[[1 2] [3 4]]'`, a string in
double quotes, or a bool as `true`/`false`. In zsh, brackets need quotes.
`x=@file` reads the value from a file, `x=@-` from stdin. A `.npy` or `.pb`
file is read as a tensor and must have the exact type of the output it feeds.

**Output files** are chosen by extension: `.npy` for NumPy (`np.load`), `.pb`
for a `TensorProto` (`tf.io.parse_tensor`), which also supports strings. An
output written to a file is not printed.

```bash
empiric node run nodes/y.pbtxt --input 'x=[1 2 3]' --output y=@y.npy    # np.load("y.npy")
empiric node run nodes/y.pbtxt --input 'x=[1 2 3]' --output y:0=@y.pb   # tf.io.parse_tensor
empiric node run nodes/y.pbtxt --input x=@y.npy                          # [4 8 12]
```

**Errors** come with a hint. A missing value lists every placeholder the run
needs, with its type and shape (TensorFlow itself reports only the first):

```
empiric error: run: You must feed a value for placeholder tensor 'x' with dtype float (node x)
hint: --input x=<float> --input k=<int32 [? 3]>
```

A variable without a value names the node that initializes it:

```
hint: v has no value yet: run nodes/v/assign.pbtxt first, it sets it
```

**Stopping.** Ctrl+C, `kill` or closing the terminal cancels the step on the
server and closes the session, then exits with 130, 143 or 129. A second
signal exits at once. `kill -9` leaves the session on the server until
empiricd stops.

### --stat

Prints a summary of each output instead of its value. The summary is computed
on the server, so a tensor of a million values arrives as a few numbers:

```
$ empiric node run nodes/y.pbtxt --input 'x=[1 2 nan]' --stat
y:0  type float  shape [3]  size 3  min 2  max 4  mean 3  nan 1  inf 0
```

The default mode, `numerics`, gives the type, shape, size, the minimum,
maximum and mean of the non-NaN values, and the counts of NaN and Inf. The
other modes are those of `--debug`, except `no-tensor`. Outputs written to
files with `=@file` are written in full.

### --debug

Writes a summary of every tensor the run computes to the graph's logdir,
for TensorBoard's **Debugger V2** tab: it shows where a NaN or an Inf
appears first. Start a board with [`empiric board up`](board.md#board-up) to
see it.

```bash
empiric node run nodes/y.pbtxt --input x=nan --debug          # full-health
empiric node run nodes/y.pbtxt --input x=3 --debug=shape
```

| Mode | What is recorded |
|---|---|
| `full-health` | (default) counts of NaN, -Inf, +Inf, negative, zero and positive values |
| `concise-health` | counts of NaN, -Inf and +Inf |
| `curt-health` | whether there is any NaN or Inf |
| `shape` | type, rank, shape and size |
| `no-tensor` | only that the op ran |

The mode must be given with `=`, since the next argument is the node. Debug
ops are added only to this run's copy of the graph, which has only the part it
needs, and Debugger V2 shows that part; the graph does not change. Full tensor
values are not recorded: TensorBoard's plugin deadlocks on them. To start over, remove all `tfdbg_events.*` files in the logdir together.

## Attribute values

`--attr` of `mk` and `ch` reads a value according to the attribute's type in
the op's signature:

| Type | Example |
|---|---|
| type | `T=float`, `dtype=int64` |
| int, float, bool, string | `N=2`, `alpha=0.2`, `transpose_a=true`, `padding=SAME` |
| shape | `shape='[? 3]'` (`?` is an unknown dimension), `shape='?'` (unknown rank) |
| tensor | `value='[1 2]'`, `value=5`, `value='"text"'` |
| list of types, ints, floats, bools, strings or functions | `strides='[1 2 2 1]'`, `branches='[Then Else]'` |
| list of shapes | `output_shapes='[[] [? 3]]'`, each shape as above |
| function | `f=Double`, the name of a function of the library |
| anything else, such as a function with attributes of its own | an `AttrValue` in braces, in the protobuf text format: `f='{ func { name: "Double" attr { ... } } }'` |

Run [`empiric op show <Op>`](op.md#op-show) to see an op's attributes, their
types and defaults.

A function that an attribute names, such as the `f` of a `MapDataset`, must be
a function of the library or an op: of another, `mk` and `ch` say `f: no
function Nope; empiric fn mk makes it`, and so does `empiric check`. Its signature is not
checked against the dataset: TensorFlow checks it only when the dataset runs,
so a function of other types fails at the first `IteratorGetNext`, not on
write.

```bash
empiric fn mk library/Double --input x:int64 --output y:int64 --ret y=x
empiric node mk library/Double/nodes/s.pbtxt AddN --input x --input x
empiric fn ch library/Double --ret y=s
empiric node mk nodes/map.pbtxt MapDataset --input range --attr f=Double \
    --attr 'output_types=[int64]' --attr 'output_shapes=[[]]'
```

## Nodes in a function body

`mk`, `ch` and `rm` work on `library/<f>/nodes/<name>.pbtxt` too. The change is
checked together with the function and with what calls it.
In a body:

- Inputs are written as in the graph, `--input mul` or `--input mul:1`; they are
  converted to body form, `mul:z:0`. An argument of the function is written
  by its name, `--input x`.
- TensorFlow infers no attributes in a body, so `mk` and `ch` infer them
  themselves: types from the inputs and `N` from their count.
- Body files have no shebang and cannot be run.
- `rm` keeps a node that the function returns, even with `--recursive`.
