# src/lib/graph/

## Purpose

A computational graph, read from a `GraphDef` of TensorFlow.

## Rules

- Only `graph.cc` includes TensorFlow; `graph.h` does not, so the code that uses
  it builds fast. A command with this module links `libtensorflow_framework`.
- The inputs of a node are as in the `GraphDef` (`x`, `x:1`, `^x`), and their
  order matters. `InputNode()` gives the name of the node of an input.
- The attributes of a node are sorted by name; their values are in the text
  format of an `AttrValue`, such as `type: DT_FLOAT`.
- `LoadGraph()` throws `std::runtime_error` with the message of TensorFlow.
- The functions of the `library` are read with their bodies. In a body, an
  input `x` is an argument and `mul:z:0` an output of a node: `IsArgument()`
  tells them apart.
- A node calls a function by an attribute (`f`, `then_branch`, `branches.0` for
  a list) or by its operation (`op`). `Node::calls` has both.
- The gradients of the `library` are not read.
