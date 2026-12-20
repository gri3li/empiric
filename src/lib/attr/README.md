# src/lib/attr/

## Purpose

The attributes of a node from short text, as a command line gives them:
`T=float`, `shape='[? 3]'`, `value='[1 2]'`. For `empiric node mk` and
`empiric node ch`; the ops of TensorFlow, for `empiric op`.

## Rules

- A value is read by the type of the attribute in the `OpDef` of the op, from
  the registry of TensorFlow (`OpDefOf()`); an attribute the op has not is an
  error that names those it has.
- An op TensorFlow does not know throws `std::runtime_error`, not
  `std::invalid_argument`: it is a refused node, exit 1, not a wrong command
  line. Its `hint:` names up to 5 ops of `SimilarOps()`, by the edit distance
  of their names in lower case (`matmul` gives `MatMul`), or else those that
  have the name in them; internal ops, `_Send` and the like, are left out.
- `OpDefOf(op, graph)` is the signature of a function of the graph, which is
  an `OpDef`, before the registry: a call of a function is made as a node of
  an op.
- A node of the body of a function is made as one of the graph:
  `BodyInput()` turns `mul` and `mul:1` into the form of a body, `mul:z:0`,
  by the outputs of its op, a list counted by the attributes of the node;
  `InferInBody()` sets what TensorFlow infers in a graph but not in a body,
  the types of the inputs and `N`, by the signature for an argument and by
  the node for an output.
- `AllOps()` is the registry of TensorFlow, and `Devices()` the devices
  that an op has a kernel for, for `empiric op`.
- `Set()` returns the type it guessed for a tensor, so a command can note an
  int32 that the user may not want. A `dtype` it changes, with no tensor
  given, converts the tensors of the node by `Convert()`: TensorFlow does not
  check a `Const` whose `dtype` is not that of its value when it builds the
  graph, only when it runs. `Convert()` keeps the shape and the values,
  reads `tensor_content` too, and refuses a value that is not one of the new
  type, such as 1.5 as int32.
- A tensor is text of [tensor/](../tensor/README.md), of the type of `dtype`;
  without `dtype`, of a type guessed as Python does, which sets `dtype` too.
  Its values go into `int_val`, `float_val`..., so the file stays readable.
- What the short forms do not cover is an `AttrValue` in braces, in the text
  format.
- `Inferred()` names the attributes TensorFlow infers from the inputs, such
  as `T` and `N` of `AddN`, so that a change of the inputs can drop them.
- An error of a value throws `std::invalid_argument`, `"<name>: why"`.
