# empiricd

The daemon: it mounts a graph as a file system and runs a TensorFlow server for
it, in the foreground.

```
empiricd [-l <host:port>] [--op-library <path>]... [-v...] <source> <target>
```

Usually you start it with [`empiric mount up`](mount.md#mount-up), which runs
it in the background, keeps its log and waits until the graph is mounted. Run
it by hand to watch its log in the terminal, or as the main process of a
container.

| Option | Meaning |
|---|---|
| `<source>` | The graph: a `.pbtxt` (text) or `.pb` (binary) `GraphDef`. Changes are saved to it. |
| `<target>` | The directory to mount it at; it must exist. |
| `-l, --listen <host:port>` | Where the TensorFlow server listens; `127.0.0.1:1561` by default. See [Addresses](mount.md#addresses). |
| `--op-library <path>` | Load a library of [custom ops](../concepts.md#custom-ops); repeatable. One that cannot be loaded makes empiricd exit with 1. |
| `-v, --verbose` | Log more: `-v` warnings, `-vv` what it does, `-vvv` every FUSE request and TensorFlow's debug log. |
| `-h, --help` | Print the help and exit. |
| `-V, --version` | Print the versions and exit. |

It stops on SIGINT, SIGTERM, SIGHUP or `fusermount3 -u`: it unmounts and
exits with 0. An unreadable graph, a port in use or a bad mount point make it
exit with 1 before anything is mounted.

The log goes to stderr, one line per message, with the time, pid, level and
source:

```
2026-12-15 14:03:07.123 [28566]   INFO    EMPIRICD   mounted at /mnt/graph, server grpc://127.0.0.1:1561
2026-12-15 14:03:09.530 [28566]   ERROR   EMPIRICD   write /nodes/e.pbtxt: 1:5: ...
```

When a write to a node file is refused, the shell often says nothing (it does
not report errors from `close()`); this log tells why. Use
[`empiric node mk`](node.md#node-mk) and [`ch`](node.md#node-ch) to get the
reason on the terminal instead.

A graph that TensorFlow does not accept, for example one with an op it does
not know, is mounted read-only: empiricd logs why, and every change fails with
`EROFS`.

A refused change leaves the graph as it was, and the file operation fails:

| Error | Why |
|---|---|
| `EINVAL` | TensorFlow refused it, or the text is not a node, function or graph |
| `EBUSY` | the node or function is in use, or a node outside `tmp/` would use a temporary one; `nodes/tmp` itself stays |
| `EEXIST` | the name is taken, by a node, a scope, a function or an op |
| `ENOTEMPTY` | the scope or the body of the function still has nodes |
| `ENOENT` | there is no such node, scope or function |
| `EPERM` | the file system has no place for it |
| `EROFS` | the graph is read-only |
| `EIO` | the graph file could not be saved |

For what each file operation does to the graph, see
[Concepts](../concepts.md). For how empiricd works inside, see
[Architecture](../architecture.md) and
[src/cmd/empiricd/](../../src/cmd/empiricd/README.md).
