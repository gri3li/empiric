# src/lib/mounts/

## Purpose

The mounts of empiricd on this machine, as `/proc` shows them: their graph,
directory and process. For `empiric mount` and empiricd.

## Rules

- empiricd mounts with `-o fsname=<graph>,subtype=empiricd`, the graph by its
  absolute path, escaped by `EscapeOption()`. So a mount of empiricd is a line
  of `/proc/self/mounts` of the type `fuse.empiricd` (`kType`), with the graph
  as its source: `List()` and `Find()` read them, and `mount` and `df` show
  them the same way.
- A directory is compared as the table names it, by `Path()`: absolute, with
  no symbolic links, `.`, `..` or `/` at the end. A mount whose empiricd died
  cannot be looked into, so its path stays as given.
- No file of its own, such as a pid file, is kept: what a mount is comes from
  the kernel. The process of a mount, `Daemon()`, is an empiricd of
  `/proc/<pid>/exe` whose command line names the directory, relative
  arguments taken from its `/proc/<pid>/cwd`. A zombie is not one: it has
  ended, its parent did not wait for it yet. An empiricd whose file was
  replaced, as by a rebuild, is one still: the kernel shows its `exe` as
  `empiricd (deleted)`.
- `Stderr()` is where a process writes its stderr, `/proc/<pid>/fd/2`: the
  log of an empiricd that `empiric mount up` started.
- Only the processes and mounts of this user, and of the mount namespace of
  this process (`/proc/self/mounts`), are seen: a container sees its own.
- A mount is named by its target or its source: `Resolve()`. A graph is
  mounted once (empiricd locks it), so a source names one mount.
  `MountedAlready()` is the error of a second, for `mount up` and
  empiricd alike.
- The logdir of a graph is `<graph>.events` next to it, `Logdir()`: the one
  place, for empiricd and `empiric board`, mounted or not.
- The logs of a graph, of empiricd and TensorBoard, are in `<graph>.logs`
  next to it, `Logs()`, by default.
- `Holders()` are the processes that hold a mount busy, as umount(8) says:
  their `/proc/<pid>/cwd` or a file of `fd/` in it. This process is not one.
- Linux only.
