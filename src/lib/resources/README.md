# src/lib/resources/

## Purpose

The resources of [Architecture](../../../docs/architecture.md), that is, what
runs have created and the TensorFlow server currently holds (variables,
tables, iterators): read and destroyed on the server.

## Rules

- Nothing is stored here, neither a copy nor a cache: the server's resource
  manager is the source of truth, and every call asks it.
- Each call builds a small graph for its action and runs it in its own session
  on the server at `target` (`grpc://localhost:<port>`), then frees both. It
  does not need the definition's graph.
- A resource is given by its name and the `NodeDef` that declares it, both
  taken from the definition. The action's graph recreates that node with its
  attributes (except internal ones, such as `_class`) and device, using the
  name as `shared_name`, so the server finds the same resource. How resources
  are named, and which nodes declare them, is the definition's business, not
  this module's.
- The kinds, by the op of the declaring node:

  | Kind | Ops | `Read()` | `Destroy()` |
  |---|---|---|---|
  | variable | `VarHandleOp` | its value | yes |
  | legacy variable | `VariableV2` | its value | refused |
  | table | `HashTableV2`, `MutableHashTableV2`, `MutableHashTableOfTensorsV2` | one line per entry | yes |
  | iterator | `IteratorV2`, `Iterator` | refused: reading would advance it | yes |

- `Read()` returns text in the format of [tensor/](../tensor/README.md), or
  nothing if the server has no value:
  - a variable: `VarIsInitializedOp` or `IsVariableInitialized`, then
    `ReadVariableOp` or `Identity`;
  - a table: `LookupTableExportV2`, one `<key>\t<value>` line per entry,
    sorted as text, each entry on one line (`tensor::Rows()`); a `HashTableV2`
    that was never initialized has no value (TensorFlow returns `ABORTED`).
- Recreating the declaring node creates the resource on the server if it did
  not exist, as TensorFlow does: an empty `VariableV2` or table. So a mutable
  table that never existed reads as empty, not as missing.
- `Destroy()` runs `DestroyResourceOp`, and does nothing if there is no such
  resource. A `VariableV2` is refused (`Refused`): TensorFlow destroys it only
  together with its whole container. A destroyed iterator must be recreated
  (`MakeIterator`) before a client reads from it.
- When a value and its declaration disagree, for example in `dtype`, the
  TensorFlow error is the answer (`tf::Error`).
- Calls may run concurrently from many threads: each has its own graph and
  session.
- A command that uses this module links `libtensorflow_cc` and
  `libtensorflow_framework`.
