# src/lib/mounts/

## Purpose

The empiricd mounts on this machine, as seen in `/proc`: their graph,
directory and process. Used by `empiric mount` and empiricd.

## Rules

- empiricd mounts with `-o fsname=<graph>,subtype=empiricd`, where the graph is
  given by its absolute path, escaped with `EscapeOption()`. So an empiricd
  mount is a line in `/proc/self/mounts` with type `fuse.empiricd` (`kType`)
  and the graph as its source: `List()` and `Find()` read these lines, and
  `mount` and `df` show them the same way.
- Directories are compared in the form the mount table uses, produced by
  `Path()`: absolute, with no symbolic links, `.`, `..` or trailing `/`. A
  mount whose empiricd has died cannot be inspected, so its path is kept as
  given.
- No state of our own, such as a pid file, is kept: what is mounted comes from
  the kernel. The process of a mount, `Daemon()`, is an empiricd (by
  `/proc/<pid>/exe`) whose command line names the directory, with relative
  arguments resolved against its `/proc/<pid>/cwd`. A zombie does not count:
  it has exited and its parent has not waited for it yet. An empiricd whose
  binary was replaced, for example by a rebuild, still counts: the kernel shows
  its `exe` as `empiricd (deleted)`.
- `Stderr()` is where a process writes its stderr, `/proc/<pid>/fd/2`: the log
  of an empiricd started by `empiric mount up`.
- Only the processes and mounts of the current user, in the current process's
  mount namespace (`/proc/self/mounts`), are visible: a container sees its own.
- A mount is identified by its target or its source: `Resolve()`. A graph is
  mounted at most once (empiricd locks it), so a source identifies one mount.
  `MountedAlready()` is the error for a second mount, used by both `mount up`
  and empiricd.
- The logdir of a graph is `<graph>.events` next to it, `Logdir()`: one place
  for both empiricd and `empiric board`, whether the graph is mounted or not.
- The logs of a graph, from empiricd and TensorBoard, go to `<graph>.logs`
  next to it, `Logs()`, by default.
- `Holders()` are the processes that keep a mount busy, as umount(8) puts it:
  their `/proc/<pid>/cwd` or a file in `fd/` is inside it. The current process
  is not counted.
- Linux only.
