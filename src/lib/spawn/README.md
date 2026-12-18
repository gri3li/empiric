# src/lib/spawn/

## Purpose

A program in the background, for `empiric mount up`, which starts empiricd,
and `empiric board up`, which starts TensorBoard: started apart from the
terminal, its output in a log, and what it wrote when it fails to start.

## Rules

- `Spawn()` starts a program by `posix_spawn`, in a session of its own
  (`setsid`), so the end of the terminal does not stop it, with stdin from
  `/dev/null`, stdout and stderr to the log, and the signals as by default.
  Nothing waits for it after it started: the command that waits until it
  answers reaps it only if it exits first.
- The log of a program is `<graph>.logs/<name>.log` next to the graph
  (`mounts::Logs()`), or the file of `--log-file`: `LogFile()`, which creates
  its directory. A directory that takes none is an error with `--log-file`
  in its hint, never another place in silence. A program appends to it.
- `Tail()` is what one start wrote, from the end of the log before it: the
  lines that start with its pid, as the log of empiricd has them
  ([log](../log/README.md)), or all of them if none does.
- `kLevels` are the levels of `--log-level` of both commands, `kLevel` the
  one by default, `warning`: each command turns a level into the options of
  its program.
- Linux only.
