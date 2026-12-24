# empiric mount

Manage empiricd mounts: a graph mounted at a directory, with its TensorFlow
server.

- [`mount up`](#mount-up) — mount a graph in the background
- [`mount down`](#mount-down) — unmount it and stop its server
- [`mount show`](#mount-show) — the state of one mount
- [`mount ls`](#mount-ls) — all mounts on this machine

A mount is named by its **target** (the directory, such as `/mnt/graph`) or its
**source** (the graph file, such as `graph.pbtxt`), as in `umount(8)`. A graph
can be mounted only once, so its source always names one mount.

Mounts are found through `/proc`: there are no pid files that can go stale.

## mount up

```
empiric mount up [-l <host:port>] [-f <file>] [-e <level>] [-m] [--op-library <path>]... [-o <field>]... <source> <target>
```

Starts empiricd in the background, waits until the graph is mounted, and
prints the mount's status:

```
$ empiric mount up graph.pbtxt /mnt/graph
state   up
pid     19
listen  grpc://127.0.0.1:1561
graph   /home/me/graph.pbtxt
mount   /mnt/graph
logdir  /home/me/graph.events
log     /home/me/graph.logs/empiricd.log
```

| Option | Meaning |
|---|---|
| `<source>` | The graph: a `.pbtxt` (text) or `.pb` (binary) `GraphDef`. Changes are saved to it. |
| `<target>` | The directory to mount it at. |
| `-l, --listen <host:port>` | Where the TensorFlow server listens; `127.0.0.1:1561` by default. See [Addresses](#addresses). |
| `-f, --log-file <file>` | The log, appended to; `<graph>.logs/empiricd.log` by default. |
| `-e, --log-level <level>` | What empiricd logs: `error`, `warning` (default), `info` or `debug`. |
| `--op-library <path>` | Load a library of [custom ops](../concepts.md#custom-ops); repeatable. |
| `-m, --mkdir` | Create the target directory, with its parents, if it is missing. |
| `-o, --field <field>` | Print only these status fields. |

`mount up` is idempotent: if the same graph is already mounted at the same
target, it is left as it is, whatever the options, and printed, with a note
and exit code 0. A
different graph at the target, or the same graph mounted elsewhere, is an
error: two daemons would each save their own copy of the graph and lose each
other's edits. To work on a graph twice, make a copy of it.

If empiricd fails to start, `mount up` prints what it wrote and exits with 1.
A missing target is an error unless `--mkdir` is given, so a typo does not
create a new directory.

empiric starts the empiricd that sits next to it (in the same `bin/`), never
another version from `PATH`.

## mount down

```
empiric mount down [--lazy] <target|source>
```

Stops the mount's empiricd and waits for it to exit (at most 10 s). After
that, the graph is saved and the port is free. A mount whose empiricd has died
is unmounted with `fusermount3 -u`.

As with `umount(8)`, a busy mount is not stopped. A mount is busy when some
process has its current directory or an open file in it. The error lists
those processes; `cd` out of the mount and close the files, or use `--lazy`.

| Option | Meaning |
|---|---|
| `--lazy` | Unmount even if busy: the mount leaves the tree at once, and those processes keep a directory that belongs to no mount. |

`down` of something that is not mounted is an error, so a typo does not pass
silently. The target directory is left in place.

## mount show

```
empiric mount show [-o <field>]... <target|source>
```

Prints the status of one mount (see [Status](#status)). A mount whose empiricd
has died is shown as `dead`, with a hint that `empiric mount down` cleans it
up.

```bash
empiric mount show --field listen /mnt/graph     # grpc://127.0.0.1:1561
```

## mount ls

```
empiric mount ls [-o <field>]...
```

Lists all empiricd mounts on this machine, one graph per line, dead ones
included. Each line names its mount for `mount show`:

```bash
empiric mount ls | xargs -n1 empiric mount show
empiric mount ls --field pid,mount
```

Only mounts of the current user in the current mount namespace are visible:
a container sees its own mounts.

## Status

`mount up`, `mount show`, [`board up`](board.md#board-up) and
[`board show`](board.md#board-show) print the same status, one field per
line:

| Field | Meaning |
|---|---|
| `state` | `up`, or `dead` if the process died and left the mount |
| `pid` | the process id of empiricd |
| `listen` | the server address, such as `grpc://127.0.0.1:1561` |
| `graph` | the graph file |
| `mount` | the mount directory |
| `logdir` | the TensorBoard logdir of the graph, `<graph>.events/` |
| `log` | the log file |

`-` means none. `--field <field>` prints only the values, separated by tabs, one
line per mount, for scripts.

## Addresses

`--listen` of `mount up`, [`board up`](board.md#board-up) and
[`empiricd`](empiricd.md) accepts `<host>:<port>`, `<host>` or `:<port>`; the
missing part comes from the default.

| Value | Meaning |
|---|---|
| `127.0.0.1:1561` | the default: loopback only |
| `:1562` | the default host on port 1562 |
| `0.0.0.0` | all interfaces, on the default port |
| `[::1]:1561` | IPv6 loopback |

The host must be numeric: `localhost` is refused, since what it resolves to
depends on the machine. A port in use is an error, never silently replaced, so
a restart always gets the same address. The error names the process holding
the port and suggests a free one:

```
empiric error: 127.0.0.1:1561 is in use by empiricd 1234
hint: --listen 127.0.0.1:1562 is free
```

**Security.** The TensorFlow server has no authentication, and anyone who can
reach it can run any op, including reading and writing files. Keep the
default loopback address unless you run inside an isolated container. See
[Security](../security.md).
