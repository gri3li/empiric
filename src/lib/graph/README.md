# src/lib/graph/

## Purpose

A graph of TensorFlow as its `GraphDef`: indexes of names, loading, and the
syntax of inputs. No runtime of TensorFlow: only protobuf.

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
- Locks are of the code that shares a `Graph` between threads, not of this
  module.
- A command with this module links `libtensorflow_framework`.
