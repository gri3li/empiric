# Getting started

A ten-minute tour: mount a small graph, look into it, run it, change it.

You need Docker. FUSE, which empiric is built on, exists only on Linux, so on
macOS and Windows empiric runs in a container. On Linux you can also
[install it natively](install.md).

## 1. Start the container

```bash
git clone https://github.com/<owner>/empiric.git
cd empiric
docker build --tag empiric-dev --target dev .
docker run --rm --interactive --tty --init --name empiric-dev \
    --device /dev/fuse --cap-add SYS_ADMIN \
    --volume "$PWD:/workspace" \
    --publish 127.0.0.1:6006:6006 \
    empiric-dev bash
```

The first build of the development image, with TensorFlow, takes a few
minutes. You get a shell in the container, in the project directory.
[Install](install.md#docker) explains the options; `--publish` is for
[TensorBoard](#tensorboard).

## 2. Mount the example graph

`docs/examples/mul.pbtxt` is the graph `y = x * w`, where `x` is a placeholder
and `w` is the constant 2. Build empiric, then mount a copy of the example at
`/tmp/graph`:

```bash
make build
cp docs/examples/mul.pbtxt /tmp/graph.pbtxt
empiric mount up --mkdir /tmp/graph.pbtxt /tmp/graph
cd /tmp/graph
```

`mount up` starts empiricd in the background and returns once the graph is
mounted. empiricd saves every change to the graph file, so mount a copy rather
than the example itself.

## 3. Look around

A graph is a directory tree:

```bash
ls nodes/
# tmp  w.pbtxt  x.pbtxt  y.pbtxt
cat nodes/y.pbtxt
```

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

`empiric show` adds what the file alone does not tell: the nodes around it,
with their ops and types, and what a run needs:

```bash
empiric show nodes/y.pbtxt
```

```
name    y
op      Mul
type    float
...
inputs
├─ nodes/x.pbtxt  Placeholder float
└─ nodes/w.pbtxt  Const float

consumers
-

feeds
└─ nodes/x.pbtxt  Placeholder float
```

## 4. Run a node

A node file is executable:

```bash
./nodes/y.pbtxt --input x=3
# 6
./nodes/y.pbtxt --input 'x=[1 2 3]'
# [2 4 6]
```

Forget the input, and the error says what is missing:

```bash
./nodes/y.pbtxt
# empiric error: run: You must feed a value for placeholder tensor 'x' with dtype float (node x)
# hint: --input x=<float>
```

## 5. Change the graph

A new node is a new file. TensorFlow checks it and fills in the attributes it
can infer:

```bash
echo 'op: "AddN" input: "y" input: "w"' > nodes/z.pbtxt
cat nodes/z.pbtxt          # now with N and T
./nodes/z.pbtxt --input x=3
# 8
```

The change is already saved to `/tmp/graph.pbtxt`. Every other file operation
works too: `rm`, `mv`, `mkdir` for a scope.

A plain write that TensorFlow refuses fails silently in a shell. `empiric mk`
checks first and explains:

```bash
empiric mk nodes/c.pbtxt Const --attr 'value=[1 2]'
# empiric note: c is int32, guessed from the value
# hint: --attr dtype=float makes it float
empiric mk nodes/m.pbtxt Mul --input y --input c
# empiric error: m: inputs disagree on T: y is float, c is int32
# hint: empiric node ch nodes/c.pbtxt --attr dtype=float
empiric ch nodes/c.pbtxt --attr dtype=float
empiric mk nodes/m.pbtxt Mul --input y --input c
./nodes/m.pbtxt --input x=3
# [6 12]
```

## 6. Experiment without saving

Nodes in `nodes/tmp/` run like any other but are never saved:

```bash
echo 'op: "Neg" input: "y"' > nodes/tmp/neg.pbtxt
./nodes/tmp/neg.pbtxt --input x=3
# -6
mv nodes/tmp/neg.pbtxt nodes/neg.pbtxt     # keep it after all
```

## 7. Stop

```bash
cd /
empiric mount down /tmp/graph
```

The graph, with all your changes, stays in `/tmp/graph.pbtxt`.

## Your own graph

Export any graph as a `GraphDef`, for example from a `tf.function`:

```python
import tensorflow as tf

@tf.function
def f(x):
    with tf.name_scope("layer"):
        return tf.nn.relu(x * 2.0 + 1.0)

graph = f.get_concrete_function(tf.TensorSpec([3], tf.float32)).graph
tf.io.write_graph(graph.as_graph_def(), ".", "f.pbtxt")
```

Then mount it. empiric edits it in place:

```bash
empiric mount up --mkdir f.pbtxt /tmp/f
ls /tmp/f/nodes/layer
```

## TensorBoard

The container of step 1 publishes port 6006 to the host. Mount the example
again, then start a board listening on all interfaces of the container, so
that the published port reaches it:

```bash
cp docs/examples/mul.pbtxt /tmp/graph.pbtxt
empiric mount up --mkdir /tmp/graph.pbtxt /tmp/graph
empiric board up --listen 0.0.0.0 /tmp/graph
```

Open http://localhost:6006. The Graphs tab shows the graph, updated after each
change. `empiric node run --debug` adds a run to the Debugger V2 tab, which
shows where a NaN or an Inf first appears.

## Next

- [Concepts](concepts.md) — the layout of a mount and what each operation does
- [Command reference](commands/README.md) — every command and option
- [Install](install.md) — empiric on your Linux machine, without a container
