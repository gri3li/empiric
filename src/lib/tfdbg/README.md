# src/lib/tfdbg/

## Purpose

The dumps of Debugger V2 of TensorBoard: `empiric node run --debug` adds debug
ops to the graph of its run, and the server writes a summary of each tensor.
For [empiric](../../cmd/empiric/README.md) and
[empiricd](../../cmd/empiricd/README.md).

## Rules

- The dumps go to the root of the logdir of the mount, `<graph>.events/`: the
  plugin reads only there, as one run, `__default_debugger_run__`. A
  subdirectory is not seen.
- The client adds the ops to its own `TF_Graph` of the run, after the import
  of graph.pbtxt: `Instrument()`. They are named `empiric_debug/<node>/<n>/`
  (a name of an op cannot start with `_`). graph.pbtxt does not change.
- For each output: a probe of [probe/](../probe/README.md),
  `DebugNumericSummaryV2`, then `DebugIdentityV2`, which writes; `no-tensor`
  has the identity only. The identities are targets of the
  run, so the run computes nothing more. `circular_buffer_size` is -1: each
  trace is written, none dropped.
- An output goes in as `probe::Takes()` takes it, as tfdbg of Python. A
  reference, a resource or a variant is left out: a debug op reading a
  variable before its Assign would fail the run. So are the ops of control
  flow, as a target in a frame of a loop cannot run.
- Only the nodes that the run runs, `Needed()`: from the fetches and targets
  through the inputs, not through a fed node.
- The modes are those of `probe::kModes`, the default `full-health`.
  `full-tensor` is not one: the plugin of TensorBoard deadlocks on its traces
  (its monitor of NaN reads a file under a lock that it holds already).
  `full-numerics` neither: the kernel of `DebugNumericSummaryV2` does not do
  it.
- One id of run per logdir, `RunId()`: each client and each empiricd of the
  graph writes the same, so the reader takes their file sets as one run. A
  run of another id in the logdir would make the reader refuse them all.
- Each run is a graph of its own in the plugin: a new `ContextId()`.
- The reader takes the graphs only from the first file set, by the time of its
  metadata. So the client keeps a main set, `tfdbg_events.<seconds>.empiric`,
  made at the first `--debug` and before any trace, and appends a
  `DebuggedGraph` and a `GraphOpCreation` of each node to its `.graphs` at
  each run: `WriteGraph()`. The writers lock `.tfdbg.lock` in the logdir. The
  metadata is the last file made, so a set is seen whole.
- The server writes the traces through the writer of TensorFlow, one per
  process and logdir, to a set `tfdbg_events.<seconds>.<host>`. It keeps them
  in a buffer: `Flusher` of empiricd writes them to the disk each second and
  at its end.
- Two empiricd of the graph whose first runs with `--debug` are in the same
  second name their sets the same, and the second writes over the first. One
  empiricd ends before the next starts (the lock of the logdir), so it takes
  an unmount, a mount and two runs within a second.
- To start the dumps over, remove all the `tfdbg_events.*` together: without
  the main set the traces of the others have no graph.
