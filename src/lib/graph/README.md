# src/lib/graph/

## Purpose

A computational graph: a `GraphDef` of TensorFlow and what its nodes mean.

## Rules

- The graph is the `GraphDef` itself, not a copy: `LoadGraph()` returns it, and
  the code works with its `NodeDef` and `FunctionDef`. A command with this
  module links `libtensorflow_framework`.
- `LoadGraph()` throws `std::runtime_error` with the message of TensorFlow.
- The inputs of a node are as in the `GraphDef` (`x`, `x:1`, `^x`), and their
  order matters. `InputNode()` gives the name of the node of an input.
- In the body of a function of the `library`, an input `x` is an argument and
  `mul:z:0` an output of a node: `IsArgument()` tells them apart.
- `Text()` gives a message as in a `.pbtxt`; `AttrText()` gives an attribute
  value in short, such as `type: DT_FLOAT`.
- A node calls a function by an attribute (`f`, `then_branch`, `branches.0` for
  a list) or by its operation (`op`). `Calls()` gives both.
- The gradients of the `library` are not read.
