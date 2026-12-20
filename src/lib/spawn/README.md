# src/lib/spawn/

## Purpose

Starts a program in the background, for `empiric mount up` (which starts
empiricd) and `empiric board up` (which starts TensorBoard): detached from the
terminal, with its output in a log, and with what it wrote available if it
fails to start.

## Rules

- `Spawn()` starts a program with `posix_spawn` in its own session (`setsid`),
  so closing the terminal does not stop it, with stdin from `/dev/null`,
  stdout and stderr to the log, and default signal handling. Nothing waits for
  it once started: the command that waits until it answers reaps it only if
  it exits first.
- A program's log is `<graph>.logs/<name>.log` next to the graph
  (`mounts::Logs()`), or the file given by `--log-file`: `LogFile()`, which
  creates its directory. If the log cannot be created there, it is an error
  with `--log-file` in its hint; another location is never chosen silently.
  The program appends to the log.
- `Tail()` returns what one start wrote, from the position where the log ended
  before it: the lines that start with its pid, as in the empiricd log
  ([log](../log/README.md)), or all of them if none does.
- `kLevels` are the `--log-level` values of both commands, and `kLevel` is the
  default, `warning`: each command translates a level into its program's
  options.
- Linux only.
