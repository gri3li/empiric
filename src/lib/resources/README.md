# src/lib/resources/

## Purpose

The resources of [ARCHITECTURE.md](../../../ARCHITECTURE.md), what a run has
made and the server of TensorFlow holds now (variables, tables, iterators):
read and destroyed there.

## Rules

- Nothing is kept here, no copy and no cache: the resource manager of the
  server is the truth, and each call asks it.
- A call makes a small graph for its action and runs it in a session of its
  own on the server at `target` (`grpc://localhost:<port>`), then frees both.
  It does not need the graph of the definition.
- A resource is given by its name and the `NodeDef` that declares it, both
  from the definition. The graph of the action makes that node again with its
  attributes (but internal ones, such as `_class`) and device, and with the
  name as `shared_name`, so the server finds the same resource. How a
  resource is named, and which nodes declare one, is of the definition, not of
  this module.
- The kinds, by the operation of the declaration:

  | Kind | Operations | `Read()` | `Destroy()` |
  |---|---|---|---|
  | variable | `VarHandleOp` | its value | yes |
  | old variable | `VariableV2` | its value | refused |
  | table | `HashTableV2`, `MutableHashTableV2`, `MutableHashTableOfTensorsV2` | a line per entry | yes |
  | iterator | `IteratorV2`, `Iterator` | refused: it would move | yes |

- `Read()` gives text of [tensor/](../tensor/README.md), or none if the
  server has no value:
  - a variable: `VarIsInitializedOp` or `IsVariableInitialized`, then
    `ReadVariableOp` or `Identity`;
  - a table: `LookupTableExportV2`, a line `<key>\t<value>` per entry, sorted
    as text, each on one line (`tensor::Rows()`); a `HashTableV2` never
    initialized has none (TensorFlow says `ABORTED`).
- Making the node of the declaration makes the resource on the server if
  there was none, as TensorFlow does: an empty `VariableV2` or table. So a
  mutable table that never was reads as empty, not as none.
- `Destroy()` runs `DestroyResourceOp`, and does nothing if there is no such
  resource. A `VariableV2` is refused (`Refused`): TensorFlow destroys it only
  with its whole container. A destroyed iterator must be made again
  (`MakeIterator`) before a client reads from it.
- When the value and its declaration disagree, such as in `dtype`, the error
  of TensorFlow is the answer (`tf::Error`).
- Calls may run at once, from many threads: each has its own graph and
  session.
- A command with this module links `libtensorflow_cc` and
  `libtensorflow_framework`.
