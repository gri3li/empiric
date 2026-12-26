# empiric check

```
empiric check [<path>]
```

Checks the whole graph of a mount and prints all that is wrong with it, a
problem a line, each with its file:

```
$ empiric check
nodes/no_input.pbtxt: no node gone
nodes/no_op.pbtxt: no op or function NoSuchOp
nodes/wrong_type.pbtxt: takes x as double, it is float
library/Broken/nodes/neg.pbtxt: no node gone
```

`<path>` is any path of the mount, the current directory by default. The whole
graph is checked wherever it is. For a graph with no problems it prints nothing
and exits with 0; otherwise it exits with 1. So a script can check a graph
before it is committed:

```bash
empiric check /mnt/graph && git commit graph.pbtxt
```

[`node run`](node.md#node-run) checks only the part of the graph that it needs.
A program that imports the graph file whole, such as one in Python, needs all
of it to be right.

**What it finds.** In the nodes of the graph and of every function:

- an input, a colocation or a `ret` that names no node, or an output that the
  node does not have;
- an op, or a function named in an attribute, that does not exist;
- a tensor, such as the `value` of a `Const`, whose numbers are of another type
  than it says, which TensorFlow would read as 0;
- an attribute that is missing, wrong, or not of the op. TensorFlow ignores one
  that is not of the op, but it is most often a typo;
- a wrong number of inputs, or an input of a wrong type.

When there is nothing of that, TensorFlow checks the graph and each function as
a whole. That finds shapes that do not fit and cycles. TensorFlow stops at its
first error, so there is one at a time, of `nodes` or of the
`function.pbtxt` of a function.

**What is no problem.** A node that takes a broken node is not listed: only the
broken one is. Neither is a node without an attribute that its inputs tell,
such as `T`: a run fills it in.
