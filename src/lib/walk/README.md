# src/lib/walk/

## Purpose

The nodes around a node of a graph, for `empiric node show` and the hint of
`empiric node run`: its inputs, its consumers, the placeholders a run of it
needs, and what a node says about its output.

## Rules

- `Edges()` returns the edges of every node at once, from a single version of
  the graph: for each node, either its inputs in order, with `^` for a control
  input and `:1` for a non-first output, or its consumers, each listed once,
  control consumers included.
- `Area()` treats a function's graph like a graph of nodes: the nodes of its
  body, with its arguments, which have no files, left out of their inputs.
- `Feeds()` walks through inputs the way a run does, control inputs included.
  A node given a value, for example with `--input`, is not walked through, nor
  is anything only it needs. A `PlaceholderWithDefault` needs no value: its
  default is walked through instead.
- `TypeOf()` is the type of output 0, according to the op's `OpDef` from
  [attr](../attr/README.md): either a fixed type or the attribute it refers
  to, such as `T` of `Mul`, the first element of a list, or `output_types` of
  `IteratorGetNext`. An op with no outputs, such as `WriteScalarSummary`, has
  no type even though it has a `T`: that `T` belongs to an input. It is also
  `""` for a function called as an op.
- `ShapeOf()` is just the `shape` attribute, as text in the format of
  [tensor](../tensor/README.md): `[? 3]`, `?` for an unknown rank, `""` when
  absent; shapes are not inferred. A `resource` output, as of `VarHandleOp`,
  has no shape: its `shape` attribute describes the value it holds.
