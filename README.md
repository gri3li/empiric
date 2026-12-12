# Tensorflow Virtual Filesystem

A computational graph execution environment that uses the file system as its
primary interface.

## The idea

A graph is a directory tree: every node is a directory, its operation and
attributes are files, its inputs are links to other nodes. So the usual tools
(`ls`, `cat`, `grep`, `find`) are enough to look into a graph.

For `y = x * w`:

```
nodes/y/def          the whole node, as in the GraphDef
nodes/y/op           Mul
nodes/y/attrs/T      type: DT_FLOAT
nodes/y/inputs/0     -> ../../x
```

The functions of the graph are next to its nodes, in `functions/`, and a node
that calls one links to it: `nodes/y/calls/f -> ../../../functions/f`.

## Status

An early prototype. It mounts a `GraphDef` of TensorFlow, from a `.pbtxt` or a
`.pb` file, as a read-only file system, and runs a server of TensorFlow at
`grpc://localhost:2222` while mounted: `tfvfsd --help` lists the options. The
file system does not run the graph yet.

## Try it

You need Docker: FUSE exists on Linux only, so tfvfs runs in a container.

```bash
tool/shell.sh
```

In the container, start `tfvfsd` with the example `y = x * w` of
`example/mul.pbtxt` (`example/square.pbtxt` has a function). It mounts the
graph at `/tmp/vfs` and runs a server of TensorFlow:

```bash
tool/start.sh
```
```bash
cat /tmp/vfs/nodes/y/def
```
```bash
tool/stop.sh
```

A graph of your own, such as one of a `tf.function`:

```python
import tensorflow as tf

@tf.function
def f(x):
    with tf.name_scope("layer"):
        return tf.nn.relu(x * 2.0 + 1.0)

graph = f.get_concrete_function(tf.TensorSpec([3], tf.float32)).graph
tf.io.write_graph(graph.as_graph_def(), ".", "f.pbtxt")
```
```bash
tool/start.sh f.pbtxt
```
```bash
ls /tmp/vfs/nodes/layer
```

## Development

Start at [CONTRIBUTING.md](CONTRIBUTING.md).
