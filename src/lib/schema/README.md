# src/lib/schema/

## Purpose

The schema of [ARCHITECTURE.md](../../../ARCHITECTURE.md), what to compute:
a graph of TensorFlow as its `GraphDef`, with indexes of names, loading and saving,
the syntax of inputs, and the changes that keep its structure right. No
runtime of TensorFlow: only protobuf.

## Rules

- The `GraphDef` is the graph itself, with no wrapper: the code works with its
  `NodeDef` and `FunctionDef`. `Graph` holds it with indexes that point into
  it, so `Graph` is not copied or moved, and a change of `def` is followed by
  `Reindex()`.
- The indexes are sorted by name, so the nodes of a scope (`dense/MatMul` in
  `dense`) are next to each other. A function is indexed by the name of its
  signature, with the nodes of its body.
- `Load()` reads text if the name ends in `.pbtxt`, binary otherwise, and
  throws `std::runtime_error` with the message of TensorFlow.
- An input is as in the `GraphDef`: `x`, `x:1`, `^x`, and `mul:z:0` in the body
  of a function, where `x` is an argument. `InputNode()` gives the node or the
  argument, `IsArgument()` tells them apart.
- `Save()` writes as `Load()` reads, through a temporary file next to the
  graph and a rename: the file has the old graph or the new one.
- The changes (`edit.h`) are of the nodes of the graph, not of the bodies of
  functions. Each changes a `GraphDef` or throws `EditError` with a `Fault` and
  leaves it as it was:
  - `Put()` adds or replaces a node whose inputs are of nodes that exist;
  - `Remove()` refuses a node that is an input of another (`kInUse`);
  - `Rename()` and `RenameScope()` rewrite the inputs (`x`, `x:1`, `^x`) and
    the colocations (`_class: "loc:@x"`) that name the nodes.
- A scope is the names with its prefix: `RenameScope("a", "b")` moves `a/...`
  to `b/...`, and the node `a` itself stays.
- Whether TensorFlow accepts a changed graph is for
  [runtime/](../runtime/README.md).
- Locks are of the code that shares a `Graph` between threads, not of this
  module.
- A command with this module links `libtensorflow_framework`.
