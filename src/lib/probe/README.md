# src/lib/probe/

## Purpose

Probes: ops added to the graph of a run, after an output, that sum a tensor
up on the server, so that a client gets a few numbers instead of the tensor.
For [tfdbg/](../tfdbg/README.md), which writes them for Debugger V2 of
TensorBoard (`empiric node run --debug`).

## Rules

- A probe is `DebugNumericSummaryV2` of TensorFlow, by its mode
  (`TensorDebugMode` of `debug_event.proto`): `no-tensor` (no probe, the
  output itself), `curt-health`, `concise-health`, `full-health`, `shape`
  (`kModes`, `ModeOf()`). Its output is a vector of doubles, laid out by the
  mode.
- `full-numerics` is not a mode: the kernel does not do it, "Unimplemented
  tensor debug mode: 6". `full-tensor` neither: it is the tensor itself, not
  a sum of it.
- `Takes()` tells whether a mode takes an output, as tfdbg of Python: the
  health modes floats, `shape` numbers and bool, `no-tensor` all. Never a
  reference, a resource or a variant, nor an output of an op of control flow,
  as `Switch` or `Enter`: a probe after one could be in a frame of a loop.
- `Add()` adds the probe to a `TF_Graph` of the client, the graph of a run
  imported from `graph.pbtxt`: `graph.pbtxt` itself does not change.
- What a client does with the sum is not of this module: tfdbg writes it to
  the logdir with `DebugIdentityV2`.
