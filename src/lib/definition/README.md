# src/lib/definition/

## Purpose

The definition from [Architecture](../../../docs/architecture.md), that is, what
to compute: a TensorFlow graph as its `GraphDef`, with name indexes, loading
and saving, the edits that keep its structure valid, and the
TensorFlow check (`check.h`). Nothing here runs a graph: there is no session.

## Rules

- The `GraphDef` is the graph itself, with no wrapper: the code works with its
  `NodeDef`s and `FunctionDef`s directly. `Graph` holds it together with
  indexes that point into it, so `Graph` is never copied or moved, and every
  change to `def` is followed by `Reindex()`.
- The indexes are sorted by name, so the nodes of a scope (`dense/MatMul` in
  `dense`) are next to each other. A function is indexed by its signature
  name, together with the nodes of its body.
- `Graph::declarations` indexes the resources the graph declares (see
  docs/architecture.md), by `inner::definition::Resource`. If two nodes declare
  the same resource, the first one wins.
- `Load()` reads text if the file name ends in `.pbtxt` and binary otherwise,
  and throws `std::runtime_error`, as `<file>:<line>:<column>: <message>` for
  text. A text file is parsed like `graph.pbtxt`
  (`inner::definition::TextParser`), so the `#` lines above a node become its
  comment. A binary file keeps the comment as the
  attribute. A binary file that is not a `GraphDef`, such as a
  `saved_model.pb`, is rejected.
- Inputs are written as in the `GraphDef`: `x`, `x:1`, `^x`, and `mul:z:0` in a
  function body, where `x` is an argument (`inner::definition::Input`).
- `Save()` writes in the format `Load()` reads, through a temporary file next
  to the graph and a rename, so the file always holds either the old graph or
  the new one. A saved `.pbtxt` is byte for byte the text of `graph.pbtxt`. The
  graph is saved only after a change: empiricd does not rewrite the file when
  it starts.
- The text of the files is that of `inner::definition::TextFormatter` and
  `TextParser`. A node's times are `inner::definition::Times`; only the graph
  file stores them.
- `Stamp(next, before, now)` sets them after a change, matching nodes by name:
  a node identical except for its times keeps the times from `before`; a
  changed node gets `_mtime` and `_ctime` set to now; a new node gets all
  three; a node that has an `_mtime` but is not in `before` (a renamed node)
  gets only `_ctime`. A node with its own `_mtime`, as set by utimens, keeps
  it. So rewriting the same text changes no times, and writing times by hand
  sets them. Nodes in a function body get times the same way, matched by
  function name and node name: a renamed function counts as new, so its
  nodes, which already have an `_mtime`, keep their times.
- A node without times, as in a graph created elsewhere, gets the time of the
  graph file at `Load()` (`Graph::loaded`), not 1970; nothing is added until
  the node changes, so an unchanged graph is not rewritten.
- The changes of a graph are those of `inner::definition::NodeEditor` and
  `FunctionEditor`, by the rules of `Validator`.
- TensorFlow checks a function body only where a node calls it.
  `CheckFunction()` checks a function with a call of its own in a scratch graph
  with the library, one placeholder per argument; a function whose arguments
  take their types from attributes, or are resources or variants, is checked
  only through its existing calls. `IsOp()` tells whether a name belongs to
  the op registry; no function may use such a name.
- `Functionalize(def, scope)` (`loop.h`) turns the control flow v1 loops in a
  scope, the `Enter`, `Merge`, `Switch`, `NextIteration` and `Exit` frames of
  `tf.while_loop`, into `While` nodes with one function for the condition and
  one for the body, and any `tf.cond` inside them into an `If`. It uses
  TensorFlow's XLA pass, `FunctionalizeControlFlow`, on a C++ `Graph`. The
  names are TensorFlow's, such as `_functionalize_body_0`; the client renames
  them (`empiric fn mk --from-loop`).
- `Persistent()` returns the graph without its temporary nodes: the graph as
  it is saved, and as TensorBoard shows it.
- Whether TensorFlow accepts a graph is decided by `Checked` (`check.h`), a
  `TF_Graph` built from a `GraphDef`:
  - `Checked(def)` imports the whole `GraphDef`, which checks every node
    against the op registry and infers the shapes;
  - `Extend(node)` adds a node with `TF_NewOperation`. TensorFlow fills in the
    attributes that follow from the inputs (`T`, `N`) and the defaults;
  - a `TF_Graph` can only grow: nodes cannot be removed or changed. For that, a
    new `Checked` is built from the changed `GraphDef`. `Complete(node)`
    returns the attributes of a node that replaces another, as `Extend()`
    would, using a scratch graph whose inputs are placeholders with the types
    and shapes found here. The scratch graph gets the functions of the graph
    too, so that a node that calls one, whose op is the function, is known
    there: without them, `node ch` on a call, or a write that makes it call
    another function, failed with "Op type not registered";
  - `Canonical(name)` returns a node as TensorFlow keeps it, with all its
    attributes;
  - `InputTypes(name)` and `OutputTypes(name)` return the types TensorFlow
    infers, with reference types encoded as the type plus 100.
- `CheckPut(def, node)` checks a node put into a graph the way empiricd puts a
  written one, structure first, and returns the completed node. It is for a
  client, such as `empiric node mk` and `ch`, to explain a refusal before
  writing; empiricd instead keeps its own `Checked` between changes. For a
  node in a function body, the whole graph is checked and the function too,
  with `CheckFunction()`, and the node is returned as is, since TensorFlow
  keeps a body as written.
- All our own checks run before `TF_NewOperation`: a description can only be
  freed by `TF_FinishOperation`, which may add the node. `Has()` tells whether
  a failed `Extend()` left the node in the graph.
- One of these checks is for input types (`CheckTypes()`): a fixed-type
  argument, a given attribute, or else the first input bound to an attribute
  sets the type, and an input of a different type is refused with both names,
  `m: inputs disagree on T: p is float, c is int32`, plus a `hint:` line:
  set the `dtype` of a node that has one (a `Const` first, since its type is
  guessed from its value), or `Cast` the output of the other. TensorFlow would
  report this with the whole `OpDef`. In the scratch graph of `Complete()`,
  each placeholder stands in for its input, whose name is the one reported.
- An attribute the op does not have is refused, except internal ones such as
  `_class`; TensorFlow itself would only log it.
- In a list of inputs, a list without a size attribute takes all the remaining
  inputs, as in `AddN(x, y, z)`; two such lists are refused.
- Locking is the job of the code that shares a `Graph` or a `Checked` between
  threads, not of this module.
- A command that uses this module links `libtensorflow_framework`, and with
  `check.h` also `libtensorflow_cc`.
