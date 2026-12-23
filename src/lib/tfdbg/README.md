# src/lib/tfdbg/

## Purpose

TensorBoard Debugger V2 dumps: `empiric node run --debug` adds debug ops to
the graph of its run, and the server writes a summary of each tensor. Used by
[empiric](../../cmd/empiric/README.md) and
[empiricd](../../cmd/empiricd/README.md).

## Rules

- The dumps go to the root of the mount's logdir, `<graph>.events/`: the plugin
  reads only there, as a single run, `__default_debugger_run__`.
  Subdirectories are not seen.
- The client adds the ops to its own `TF_Graph` of the run, after importing
  `graph.pbtxt`: `Instrument()`. They are named `empiric_debug/<node>/<n>/`
  (an op name cannot start with `_`). `graph.pbtxt` does not change.
- For each output: a probe from [probe](../../inner/probe/mode.h),
  `DebugNumericSummaryV2`, followed by `DebugIdentityV2`, which writes it;
  `no-tensor` has only the identity. The identities are run targets, so the
  run computes nothing extra. `circular_buffer_size` is -1: every trace is
  written, none are dropped.
- An output is included if `probe::Builder::Takes()` accepts it, as in Python's tfdbg.
  References, resources and variants are left out: a debug op reading a
  variable before its `Assign` would fail the run. So are control flow ops,
  since a target inside a loop frame cannot run.
- Only the nodes the run actually executes are instrumented, `Needed()`:
  reached from the fetches and targets through inputs, but not through a fed
  node.
- The modes are those of `probe::Mode::kModes`; the default is `full-health`.
  `full-tensor` is not supported: the TensorBoard plugin deadlocks on its
  traces (its NaN monitor reads a file under a lock it already holds). Nor is
  `full-numerics`: the `DebugNumericSummaryV2` kernel does not implement it.
- One run ID per logdir, `RunId()`: every client and every empiricd of the
  graph writes the same ID, so the reader treats their file sets as one run. A
  run with another ID in the logdir would make the reader reject them all.
- Each run is a separate graph in the plugin: a new `ContextId()`.
- The reader takes graphs only from the first file set, by the time in its
  metadata. So the client keeps a main set, `tfdbg_events.<seconds>.empiric`,
  created on the first `--debug` run before any trace, and on every run
  appends a `DebuggedGraph` and a `GraphOpCreation` per node to its
  `.graphs` file: `WriteGraph()`. Writers lock `.tfdbg.lock` in the logdir.
  The metadata file is created last, so a set is only seen when complete.
- The server writes traces through TensorFlow's writer, one per process and
  logdir, to a set `tfdbg_events.<seconds>.<host>`. The writer buffers them:
  empiricd's `Flusher` writes them to disk every second and on exit.
- If two empiricd processes of the same graph have their first `--debug` runs
  within the same second, they give their sets the same name, and the second
  overwrites the first. One empiricd exits before the next starts (the logdir
  lock), so this takes an unmount, a mount and two runs within one second.
- To start the dumps over, remove all `tfdbg_events.*` files together: without
  the main set, the traces of the others have no graph.
