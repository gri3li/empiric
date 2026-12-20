# src/lib/probe/

## Purpose

Probes: ops added to the graph of a run after an output, which summarize a
tensor on the server, so a client gets a few numbers instead of the whole
tensor. Used by [tfdbg/](../tfdbg/README.md), which writes them for
TensorBoard's Debugger V2 (`empiric node run --debug`), and by
`empiric node run --stat`, which fetches them.

## Rules

- A probe is TensorFlow's `DebugNumericSummaryV2` in one of its modes
  (`TensorDebugMode` in `debug_event.proto`): `no-tensor` (no probe, the output
  itself), `curt-health`, `concise-health`, `full-health`, `shape` (`kModes`,
  `ModeOf()`). Its output is a vector of doubles, laid out according to the
  mode.
- `full-numerics` is not supported: the kernel does not implement it
  ("Unimplemented tensor debug mode: 6"). Nor is `full-tensor`: it is the
  tensor itself, not a summary.
- `numerics` (`kNumerics`) is our own mode, what `full-numerics` would be: the
  `shape` summary, then the minimum, maximum and mean of the non-NaN values,
  and the counts of NaN and Inf. It is built from other ops, `Cast`, `IsNan`,
  `SelectV2`, `Min`, `Max`, `Sum`, under the probe's name: TensorFlow's `Min`
  and `Max` return NaN for a tensor containing a NaN, which would hide
  everything else. It accepts numbers and bool, like `shape`. Debugger V2 does
  not know this mode, so it is used only by clients that read the summary
  themselves, not by tfdbg.
- `ModeOf(name, modes)` looks a name up among the modes a command accepts; for
  `--debug` those are `kModes`.
- `Decode()` returns the fields of a summary, named, in the order the mode
  lays them out: `full-health`: type, rank, size, `-inf`, `+inf`, nan,
  negative, zero, positive (the last three over the finite values); `shape`:
  type, shape, size; `numerics`: type, shape, size, min, max, mean, nan, inf.
  A shape is shown the way a tensor is, `[2 3]`, and `[]` for a scalar; the
  `shape` summary keeps the last six dimensions, shown after `…` if there are
  more. min, max and mean are `-` when there are no non-NaN values, as in an
  empty tensor.
- `Takes()` tells whether a mode accepts an output, as Python's tfdbg does:
  the health modes take floats, `shape` takes numbers and bool, `no-tensor`
  takes anything. Never a reference, a resource or a variant, nor an output of
  a control flow op such as `Switch` or `Enter`: a probe after one could end
  up inside a loop frame.
- `Add()` adds the probe to the client's `TF_Graph`, the graph of a run
  imported from `graph.pbtxt`; `graph.pbtxt` itself does not change.
- What a client does with the summary is outside this module: tfdbg writes it
  to the logdir with `DebugIdentityV2`; a client fetches it and reads it with
  `Decode()`.
