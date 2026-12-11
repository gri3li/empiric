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
- The functions of the graph (its `library`) are not read yet.
