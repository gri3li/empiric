# empiric fn

Manage the functions of a graph's library, `library/` in a mount.

- [`fn ls`](#fn-ls) — list the functions
- [`fn show`](#fn-show) — a function's signature, callers and body
- [`fn mk`](#fn-mk) — create a function, from scratch, from a scope, or from a loop
- [`fn ch`](#fn-ch) — change a function's signature and outputs
- [`fn mv`](#fn-mv) — rename a function and update its callers
- [`fn rm`](#fn-rm) — remove functions with their bodies

A function is a directory: `library/<f>/function.pbtxt` holds its signature
and outputs, and `library/<f>/nodes/` holds its body, one file per node. See
[Concepts](../concepts.md#functions). The nodes of a body are edited with
[`empiric node`](node.md#nodes-in-a-function-body), like any other node.

A function is given by name, such as `SquareOf`, in the mount of the current
directory, or by path, such as `library/SquareOf`.

Every change is checked before it is written, including a test call of the
function and the nodes that call it. What does not fit between the function and
the nodes is a note, since a change of the body or of a call may mend it. What is
broken elsewhere in the graph does not matter: [`empiric check`](check.md) tells
it. `-n, --dry-run` prints what would be written instead.

## fn ls

```
empiric fn ls
```

Lists the functions of the graph, one per line, sorted by name:
`name<TAB>signature<TAB>number of callers`.

```
$ empiric fn ls
SquareOf	(x: float) -> y: float	1
```

## fn show

```
empiric fn show <function>
```

Prints a function's signature, its contract, as `op show` prints that of an
op, and its file, then its sections: `inputs` and `outputs` (each argument
with its type and description), `ret` (what each output returns), `calls`
(the files of the nodes that call it) and `body` (the files of its nodes, with
their ops).

```
SquareOf(x: float) -> y: float

  Квадрат числа.

  Умножает x на себя.

file  library/SquareOf/function.pbtxt

inputs
  x  float  Число.

outputs
  y  float  Его квадрат.

ret
  y  mul:z:0

calls
  nodes/y.pbtxt

body
  library/SquareOf/nodes/mul.pbtxt  Mul
```

The contract is the `summary` and `description` of the signature and the
`description` of each argument, written in `library/<f>/function.pbtxt`; a
function without them shows only the signature and the types.

## fn mk

```
empiric fn mk <function> [-i <name:type>]... [-o <name:type>]... [--ret <output=input>]... [-n]
empiric fn mk <function> --from <scope> [--call <name>] [-n]
empiric fn mk <function> --from-loop <scope> [--cond <function>] [--call <name>] [-n]
```

### A new function

Creates an empty function with the given signature: the same as
`mkdir library/<f>` and writing its `function.pbtxt`.

| Option | Meaning |
|---|---|
| `-i, --input <name:type>` | An argument, in order: `x:float`. |
| `-o, --output <name:type>` | An output, in order: `y:float`. |
| `--ret <output=input>` | What an output returns. The body is empty, so it must be an argument: `y=x`. |

```bash
empiric fn mk Twice --input x:float --output y:float --ret y=x
empiric node mk library/Twice/nodes/s.pbtxt AddN --input x --input x
empiric fn ch Twice --ret y=s
```

The name must not be taken by another function or by a TensorFlow op.

### From a scope: `--from`

Turns the nodes of a scope into a function and puts a call in their place,
like "extract function" in an IDE:

```bash
empiric fn mk Dense --from nodes/dense
```

- Inputs coming from outside the scope become arguments.
- Outputs used outside the scope become outputs, with the types TensorFlow
  infers, named after their nodes.
- A new node named after the scope (or `--call <name>`) calls the function,
  and the nodes outside take their inputs from it: `dense/n` becomes `dense`,
  `dense/n:1` becomes `dense:1`.
- What a function cannot hold stays in the scope: placeholders, nodes that
  declare a resource (such as variables), and nodes that use a reference
  (such as `Assign`). Their outputs come in as arguments.

A node outside the scope that sits between two nodes of the scope is an
error, since the call would then depend on its own output. In the body of a
loop of control flow v1, the way back through `NextIteration` to the next
iteration does not count, so a scope there can become a function. The new graph
is checked, and the graph file changed at once, so the command has to run where the
file is. The scope, what it takes and what takes it must
be right; the rest of the graph may be broken.

### From a loop: `--from-loop`

Turns a loop built by `tf.while_loop` in TensorFlow 1.x style (control flow v1:
`Enter`, `Merge`, `Switch`, `NextIteration`, `Exit` nodes) into a single
`While` node with one function for the body and one for the condition:

```
nodes/loop/Enter.pbtxt, Merge, Switch, ..., Exit   ->   nodes/loop.pbtxt   op: "While"
                                                        library/Loop/nodes/...
                                                        library/Loop_cond/nodes/...
```

```bash
empiric fn mk Loop --from-loop nodes/loop
```

| Option | Meaning |
|---|---|
| `--cond <function>` | The name of the condition function; `<function>_cond` by default. |
| `--call <name>` | The name of the `While` node; the scope's name by default. |

A `tf.cond` inside the loop becomes an `If` node, with its branches as
functions named after the body, such as `Loop_if_then_branch_0`. Nodes of the
body lose the scope prefix (`loop/mul` becomes `mul`), and the arguments are
named after the inputs of the `While`. The variables keep the order of the
`loop_vars` of `tf.while_loop`, and the values the loop takes from outside
come last. This uses TensorFlow's own XLA pass, so the result runs the same
as the loop did.

## fn ch

```
empiric fn ch <function> [-i <name:type>]... [--rm-input <name>]...
              [-o <name:type>]... [--rm-output <name>]... [--ret <output=input>]... [-n]
```

Changes a function's signature and outputs, and keeps its body.

| Option | Meaning |
|---|---|
| `-i, --input <name:type>` | Add an argument at the end. |
| `--rm-input <name>` | Remove an argument. |
| `-o, --output <name:type>` | Add an output at the end. |
| `--rm-output <name>` | Remove an output, and what it returns. |
| `--ret <output=input>` | Set what an output returns: an argument `y=x`, or a body node `y=mul` (`mul:z:0`). |

Removals apply first, then additions.

## fn mv

```
empiric fn mv <function> <name>
```

Renames a function. Its callers follow: the `op` of nodes that call it, and
function-valued attributes such as `body` of a `While`. The same as
`mv library/<f> library/<name>`, but checked first.

## fn rm

```
empiric fn rm [-r] [-n] <function>...
```

Removes functions together with their bodies, which `rm -r library/<f>`
cannot do: the body files would be removed in no particular order, and the
nodes the function returns cannot be removed while it returns them.

A function that a node still calls stays, and the error lists the callers:

```
hint: --recursive removes them too
```

| Option | Meaning |
|---|---|
| `-r, --recursive` | Also remove the nodes that call it, as `node rm -r` does. |
| `-n, --dry-run` | Print the files it would remove; remove nothing. |

Gradients in the library can be changed only by editing the graph file.
