# src/lib/boards/

## Purpose

The boards on this machine, that is, TensorBoard processes, as seen in
`/proc`: the logdir each one shows, where it listens, and the graph that owns
that logdir. It serves `empiric board` the way [mounts](../mounts/README.md)
serves empiricd mounts.

## Rules

- A board is a separate process, independent of mounts: it outlives a mount,
  and one board may show many logdirs. Boards are found in `/proc`, as mounts
  are: processes whose program, or first argument after python, is
  `tensorboard`. They are described by their `--logdir`, `--port`, `--host`
  and `--bind_all`, and by the options that `empiric board up` passes:
  `--samples_per_plugin`, `--purge_orphaned_data`, `--reload_interval` and
  `--window_title`, each as given or with TensorBoard's default. There is no
  pid file or other state of its own, so a TensorBoard started by hand counts
  as a board too. A zombie process does not.
- A board is identified like a mount, by its target or its source, and shows
  the graph's logdir, `<graph>.events/` next to the graph
  (`mounts::Logdir()`): `GraphOf()`, `LogdirOf()`. So a graph identifies its
  board even when it is not mounted, or no longer exists. A directory that is
  not a mount is an error: it has no graph. `NoBoard()` is the error for a
  graph without a board, worded with the name the user gave.
- The reverse lookup, `GraphOfLogdir()`: the graph of the mount that uses this
  logdir, or else a file next to the logdir that matches it; nothing for a
  logdir that belongs to no graph.
- `Listen()` is where a board listens, as it was told:
  `http://127.0.0.1:6006`, or `localhost` when no host was given.
- Only processes of the current user, in the current process's namespace, are
  visible: a container sees its own. Linux only.
