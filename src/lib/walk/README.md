# src/lib/walk/

## Purpose

The nodes around a node of a graph, for `empiric node show` and the hint of
`empiric node run`: its inputs, its consumers, the placeholders a run of it
needs, and what a node tells of its output.

## Rules

- `Edges()` gives the edges of every node at once, from one version of the
  graph: its inputs in their order, with `^` of a control input and `:1` of
  another output, or its consumers, each once, a control input too.
- `Area()` is the graph of a function as one of nodes: the nodes of its
  body, with its arguments, which have no file, left out of their inputs.
- `Feeds()` goes through the inputs as a run does, control inputs too. A
  node given a value, as by `--input`, is not gone through, nor what only
  it needs. A `PlaceholderWithDefault` needs no value: its default is gone
  through.
- `TypeOf()` is the type of output 0, by the `OpDef` of the op, of
  [attr](../attr/README.md): a fixed type, or the attribute it names, `T`
  of `Mul`, the first of a list, `output_types` of `IteratorGetNext`. An op
  with no outputs, as `WriteScalarSummary`, has none, though it has a `T`:
  that is of an input. `""` too for a function called as an op.
- `ShapeOf()` is the attribute `shape` alone, as text of
  [tensor](../tensor/README.md), `[? 3]`, `?` for an unknown rank, `""`
  for none: no shape is inferred. A `resource`, as of `VarHandleOp`, has
  none: its `shape` is of the value it holds.
