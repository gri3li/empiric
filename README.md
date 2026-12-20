# empiric

A computational graph execution environment that uses the file system as its
primary interface: a graph of TensorFlow as files, to look into, run and change
by hand. Its name is of the empirical way to work with a model, by looking and
trying, not only by reading its code.

## The idea

A graph is a directory tree: every node is a file with its `NodeDef` in the
text format of protobuf, as in `graph.pbtxt`, and a directory is a scope, as
TensorBoard groups nodes. So the usual tools (`ls`, `cat`, `grep`, `find`) are
enough to look into a graph, and `cat nodes/*.pbtxt` is a graph of its own.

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

For `y = x * w`:

```
graph.pbtxt          the whole GraphDef
nodes/x.pbtxt        name: "x"  op: "Placeholder" ...
nodes/w.pbtxt        name: "w"  op: "Const" ...
nodes/y.pbtxt        name: "y"  op: "Mul"  input: "x"  input: "w" ...
```

The node `layer/mul` is `nodes/layer/mul.pbtxt`. The functions of the graph
are in `library/`, each a directory as the graph itself:
`library/f/function.pbtxt` without its body, and the nodes of the body in
`library/f/nodes/`.

The values are apart from the graph, on the server of TensorFlow of the mount:
`resources/` has a file for each variable, table and iterator the graph
declares, read from the server at each open, such as `cat resources/dense/kernel`. `rm` of it destroys
the value; an edit of the graph never touches values. See
[ARCHITECTURE.md](ARCHITECTURE.md).

The client `empiric` gives what files alone do not, such as a node with the
nodes around it, its inputs, its consumers and the placeholders a run of it
needs, with the op, type and shape of each:

```bash
empiric node show nodes/y.pbtxt
# name    y
# op      Mul
# ...
# inputs
# ├─ nodes/x.pbtxt  Placeholder float
# └─ nodes/w.pbtxt  Const float
#
# consumers
# -
#
# feeds
# └─ nodes/x.pbtxt  Placeholder float
```

`-R` shows all the levels, and `-o` the values of fields, for a script:

```bash
cat $(empiric node show -R --inputs -o file nodes/y.pbtxt)
```

The nodes themselves are listed by `ls` and `find`; with `node show -o`, as
a table, with the types of their outputs, which no file tells:

```bash
empiric node show -o file,op,type,shape $(find nodes/ -name '*.pbtxt')
```

A node file runs its node on the server of the mount, by its first line
`#!/usr/bin/env -S empiric node run`, a comment of the text format:

```bash
./nodes/y.pbtxt --input x=3 --output w
```

`empiric board` runs TensorBoard on the logdir of a graph, `<graph>.events/`
next to it, where empiricd writes the graph and the summary ops of the graph
write the rest. A board is named as a mount is, by its target or its source:

```bash
empiric board up /tmp/vfs         # its state, pid, listen, paths
empiric board ls                # the graph of each board
empiric board show -o listen /tmp/vfs  # http://127.0.0.1:6006
empiric board down /tmp/vfs.pbtxt    # by the graph, after the unmount too
empiric board inspect /tmp/vfs     # the tags its runs wrote, from the files
```

`empiric node run --debug` writes a summary of each tensor of the run for
the tab Debugger V2 of a board: where a NaN or an Inf comes from first.

```bash
empiric node run nodes/y.pbtxt --input x=nan --debug    # full-health
empiric node run nodes/y.pbtxt --input x=3 --debug=shape
```

`--output x=@file` writes an output to a file instead of printing it:
`.npy` for NumPy, `.pb` for TensorFlow; `--input x=@file` reads one back.

```bash
empiric node run nodes/y.pbtxt --input 'x=[1 2 3]' --output y=@y.npy    # np.load("y.npy")
empiric node run nodes/y.pbtxt --input 'x=[1 2 3]' --output y:0=@y.pb   # tf.io.parse_tensor
empiric node run nodes/y.pbtxt --input x=@y.npy                          # [4 8 12]
```

`--stat` prints a sum of each output in place of its value, made on the
server, so a big tensor comes as a few numbers:

```bash
empiric node run nodes/y.pbtxt --input 'x=[1 2 nan]' --stat
# y:0  type float  shape [3]  size 3  min 2  max 4  mean 3  nan 1  inf 0
```

`empiric op` is the reference of the ops of TensorFlow, for `node mk`:

```bash
empiric op ls | grep -i matmul    # the ops, one per line
empiric op show MatMul            # inputs, attributes, an example
```

A node can be written by hand, as any file; `empiric node mk` makes one from
its op and inputs, `empiric node ch` changes some of its fields, and both
say why TensorFlow refuses a node, where a write tells
only `Invalid argument`:

```bash
empiric node mk nodes/z.pbtxt AddN -i y -i w -c 'z is y plus w.'
empiric node mk nodes/c.pbtxt Const --attr 'value=[1 2]'
empiric node ch nodes/y.pbtxt --input 1=z    # the second input
empiric node ch nodes/w.pbtxt --attr value=5
empiric node ch nodes/w.pbtxt -c 'w is the weight.'
empiric node rm -r nodes/x.pbtxt               # x and the nodes that take it
```

## Status

An early prototype. It mounts a `GraphDef` of TensorFlow, from a `.pbtxt` or a
`.pb` file, as a file system, and runs a server of TensorFlow at
`grpc://127.0.0.1:1561` while mounted, at the loopback only unless `--listen`
says otherwise: `empiricd --help` lists the options. A
written node, `rm`, `mv`, `mkdir` and `rmdir` change the graph: TensorFlow
checks each change, and the graph file is saved after it. The same goes for
`library/`: `mkdir library/f` makes a function, its `function.pbtxt` its
signature, its `nodes/` its body; `rmdir` removes one that no node calls.
`empiric fn` does the same as commands that tell why first: `fn ls`, `fn
show`, `fn mk Twice -i x:float -o y:float --ret y=x`, `fn ch`, `fn mv`,
`fn rm -r`; `fn mk Dense --from nodes/dense` makes a function of a scope, with
a node that calls it in its place, and `fn mk Loop --from-loop nodes/while`
makes a `While` of a loop of `tf.while_loop`, with `Loop` its body and
`Loop_cond` its condition. `nodes/tmp/` is for a try: its nodes run as any, live as long as
the mount and are never saved; `mv` out of it keeps a node. `empiric node run`, or a node file itself, runs a node on the server.
The commands `show`, `mk`, `ch` and `rm` of `empiric node` are at
the root too, as `docker run` is `docker container run`:
`empiric show nodes/y.pbtxt` is `empiric node show nodes/y.pbtxt`.
`empiric mount up <graph> <dir>` starts empiricd in the background,
`empiric mount ls` lists the mounts, `empiric mount show <target|source>` tells one, and `empiric mount down <target|source>` ends one.
A graph is mounted once at most.
The lines of `#` at the top of a node file, or above a node in
`graph.pbtxt`, are the comment of the node, kept in the graph and in its file.

## Try it

You need Docker: FUSE exists on Linux only, so empiric runs in a container.

```bash
tool/shell.sh
```

In the container, start `empiricd` with the example `y = x * w` of
`example/mul.pbtxt` (`example/square.pbtxt` has a function). It mounts the
graph at `/tmp/vfs` and runs a server of TensorFlow:

```bash
tool/start.sh
```
```bash
cat /tmp/vfs/nodes/y.pbtxt
```

A new node is a new file; TensorFlow checks it and fills its attributes, and
the graph is saved to `/tmp/vfs.pbtxt`, the copy of the example that
`tool/start.sh` works on:

```bash
echo 'op: "AddN" input: "y" input: "w"' > /tmp/vfs/nodes/z.pbtxt
```
```bash
cat /tmp/vfs/nodes/z.pbtxt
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

## Install

On Linux, from the sources: Debian 13, or a system close to it. The
dependencies, with TensorFlow in `.venv/`:

```bash
tool/deps.sh
```
```bash
make build PYTHON=.venv/bin/python3
```

`empiric` and `empiricd` go to `/usr/local/bin`:

```bash
sudo make install
```

Or, without `sudo`, to `~/.local/bin`, which must be in `PATH`:

```bash
make install PREFIX=~/.local
```

A graph is mounted, then unmounted, with:

```bash
empiric mount up graph.pbtxt /mnt/graph
```
```bash
empiric mount down /mnt/graph
```

A node file runs only with `empiric` in `PATH`, by its first line. The
commands use TensorFlow of the Python they were built with, `.venv/` here: they
stop working without it, and are built again after it moves.

## Development

Start at [CONTRIBUTING.md](CONTRIBUTING.md).
