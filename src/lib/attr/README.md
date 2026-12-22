# src/lib/attr/

## Purpose

Node attributes from short text, as given on a command line: `T=float`,
`shape='[? 3]'`, `value='[1 2]'`. Used by `empiric node mk` and
`empiric node ch`; it also lists TensorFlow ops for `empiric op`.

## Rules

- A value is parsed according to the attribute's type in the op's `OpDef`,
  taken from the TensorFlow registry (`OpDefOf()`); an attribute the op does
  not have is an error that lists the attributes it does have.
- An op unknown to TensorFlow throws `std::runtime_error`, not
  `std::invalid_argument`: it is a refused node (exit code 1), not an invalid
  command line. Its `hint:` lists up to 5 ops from `SimilarOps()`, ranked by
  edit distance between lowercased names (`matmul` gives `MatMul`), or
  otherwise the ops whose names contain it; internal ops such as `_Send` are
  left out.
- `OpDefOf(op, graph)` looks up the graph's functions before the registry,
  since a function signature is an `OpDef`: a function call is created like a
  node of an op.
- A node in a function body is created the same way as one in the graph:
  `BodyInput()` converts `mul` and `mul:1` into body form, `mul:z:0`, using
  the outputs of the node's op, with list lengths taken from the node's
  attributes. `InferInBody()` sets what TensorFlow infers in a graph but not
  in a body, the input types and `N`: from the signature for an argument, and
  from the node for an output.
- `AllOps()` is the TensorFlow registry, and `Devices()` the devices an op has
  a kernel for; both are for `empiric op`.
- `Set()` returns the type it guessed for a tensor, so a command can warn about
  an int32 the user may not want. When it changes `dtype` without a new tensor,
  it converts the node's tensors with `Convert()`: TensorFlow does not check
  that a `Const`'s `dtype` matches its value when it builds the graph, only
  when it runs it. `Convert()` keeps the shape and the values, also reads
  `tensor_content`, and rejects a value that the new type cannot hold, such as
  1.5 as int32.
- A tensor is text in the format of [tensor/](../tensor/README.md), of type
  `dtype`; without `dtype`, its type is guessed the way Python does, and
  `dtype` is set to it. Values are stored in `int_val`, `float_val` and so on,
  so the file stays readable.
- A function is its name, `f=Double`; a list of functions, `[Then Else]`, as
  the other lists; a list of shapes, each shape in brackets or `?`, all in
  brackets: `[[] [? 3] ?]`.
- Anything the short forms do not cover, such as a function with attributes
  of its own, is written as an `AttrValue` in braces, in the protobuf text
  format.
- `Inferred()` lists the attributes TensorFlow infers from the inputs, such as
  `T` and `N` of `AddN`, so a change of inputs can drop them.
- An invalid value throws `std::invalid_argument` with `"<name>: <reason>"`.
