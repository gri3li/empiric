# tfvfs

Mounts a graph as a read-only file system.

```bash
build/bin/tfvfs /tmp/vfs
```
```bash
fusermount3 -u /tmp/vfs
```

[tool/mount.sh](../../../tool/README.md) builds and mounts in one step. The
arguments are those of FUSE: `-f` stays in the foreground, `-d` also prints the
requests.

## The tree

```
nodes/<node>/def            the whole node as one text
nodes/<node>/op             the operation
nodes/<node>/attrs/<name>   the value of an attribute
nodes/<node>/inputs/<n>     a link to the node that is input number n
```

## How it works

`main.c` makes the whole tree in memory at the start, from the graph of
[graph](../../lib/graph/README.md), and then only answers the requests of FUSE.
It uses the high-level API of libfuse 3: `getattr`, `readdir`, `readlink` and
`read`.
