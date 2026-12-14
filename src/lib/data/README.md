# src/lib/data/

## Purpose

The data of [ARCHITECTURE.md](../../../ARCHITECTURE.md), what the values are
now: the resources of the server of TensorFlow, read and destroyed there.

## Rules

- Nothing is kept here, no copy and no cache: the resource manager of the
  server is the truth, and each call asks it.
- A call makes a small graph for its action and runs it in a session of its
  own on the server at `target` (`grpc://localhost:<port>`), then frees both.
  It does not need the graph of the schema.
- A resource is given by its name and the `NodeDef` that declares it, both
  from the schema: `VarHandleOp` or `VariableV2`. The graph of the action makes
  that node again with its `container`, `dtype`, `shape` and device, and with
  the name as `shared_name`, so the server finds the same resource. How a
  resource is named is of the schema, not of this module.
- `Read()` gives the value as text of [tensor/](../tensor/README.md), or none
  if the server has no value: `VarIsInitializedOp` or `IsVariableInitialized`,
  then `ReadVariableOp` or `Identity`. For a `VariableV2`, the check makes an
  empty variable on the server if there was none, as TensorFlow does.
- `Destroy()` runs `DestroyResourceOp`, and does nothing if there is no such
  resource. A `VariableV2` is refused (`Refused`): TensorFlow destroys it only
  with its whole container.
- When the value and its declaration disagree, such as in `dtype`, the error
  of TensorFlow is the answer (`tf::Error`).
- Calls may run at once, from many threads: each has its own graph and
  session.
- A command with this module links `libtensorflow_cc` and
  `libtensorflow_framework`.
