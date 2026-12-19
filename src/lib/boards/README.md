# src/lib/boards/

## Purpose

The boards of this machine, the processes of TensorBoard, as `/proc` shows
them: the logdir each shows, where it listens, and the graph of that logdir.
For `empiric board`, as [mounts](../mounts/README.md) is for the mounts of
empiricd.

## Rules

- A board is a process of its own, apart from the mounts: it outlives a
  mount, and one may show many logdirs. What a board is comes from `/proc`,
  as what a mount is: the processes whose program, or first argument after
  python, is `tensorboard`, by their `--logdir`, `--port`, `--host` and
  `--bind_all`, and the options that `empiric board up` passes:
  `--samples_per_plugin`, `--purge_orphaned_data`, `--reload_interval` and
  `--window_title`, each as given, or the default of TensorBoard. No pid
  file, nothing of its own; so a TensorBoard started by hand is one too. A
  zombie is not one.
- A board is named as a mount is, by its target or its source, and shows the
  logdir of the graph, `<graph>.events/` next to it (`mounts::Logdir()`):
  `GraphOf()`, `LogdirOf()`. So a graph names its board when it is not
  mounted too, and when it is gone. A directory that is no mount is an
  error: it has no graph. `NoBoard()` is the error of a graph with no board,
  as the user named it.
- The way back, `GraphOfLogdir()`: the graph of a mount whose logdir it is,
  else a file next to the logdir with that logdir; none for a logdir of no
  graph.
- `Listen()` is where a board listens, as it was told:
  `http://127.0.0.1:6006`, `localhost` when no host was.
- Only the processes of this user, and of the namespace of this process, are
  seen: a container sees its own. Linux only.
