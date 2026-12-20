# src/lib/probe/

## Purpose

Probes: ops added to the graph of a run, after an output, that sum a tensor
up on the server, so that a client gets a few numbers instead of the tensor.
For [tfdbg/](../tfdbg/README.md), which writes them for Debugger V2 of
TensorBoard (`empiric node run --debug`), and for `empiric node run --stat`,
which fetches them.

## Rules

- A probe is `DebugNumericSummaryV2` of TensorFlow, by its mode
  (`TensorDebugMode` of `debug_event.proto`): `no-tensor` (no probe, the
  output itself), `curt-health`, `concise-health`, `full-health`, `shape`
  (`kModes`, `ModeOf()`). Its output is a vector of doubles, laid out by the
  mode.
- `full-numerics` is not a mode: the kernel does not do it, "Unimplemented
  tensor debug mode: 6". `full-tensor` neither: it is the tensor itself, not
  a sum of it.
- `numerics` (`kNumerics`) is ours, what `full-numerics` would be: the sum of
  `shape`, then the least, the greatest and the mean of the values but NaN,
  and the counts of NaN and of Inf. Of other ops, `Cast`, `IsNan`,
  `SelectV2`, `Min`, `Max`, `Sum`, under the name of the probe: TensorFlow's
  `Min` and `Max` give NaN for a tensor with one, which would hide the rest.
  It takes numbers and bool, as `shape`. Debugger V2 knows it not, so it is
  of a client that reads the sum, not of tfdbg.
- `ModeOf(name, modes)` looks a name up in the modes a command takes: those
  of `--debug` are `kModes`.
- `Decode()` gives the fields of a sum, named, in the order the mode lays them
  out: `full-health` type, rank, size, `-inf`, `+inf`, nan, negative, zero,
  positive, these three of the finite values; `shape` type, shape, size; `numerics` type, shape, size, min,
  max, mean, nan, inf. A shape is as a tensor is shown, `[2 3]`, `[]` for a
  scalar; the sum of `shape` keeps the last six dimensions, shown after `…`
  for more. min, max and mean are `-` when there is no value but NaN, as of
  an empty tensor.
- `Takes()` tells whether a mode takes an output, as tfdbg of Python: the
  health modes floats, `shape` numbers and bool, `no-tensor` all. Never a
  reference, a resource or a variant, nor an output of an op of control flow,
  as `Switch` or `Enter`: a probe after one could be in a frame of a loop.
- `Add()` adds the probe to a `TF_Graph` of the client, the graph of a run
  imported from `graph.pbtxt`: `graph.pbtxt` itself does not change.
- What a client does with the sum is not of this module: tfdbg writes it to
  the logdir with `DebugIdentityV2`; a client fetches it and reads it by
  `Decode()`.
