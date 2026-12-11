# Tensorflow Virtual Filesystem

A computational graph execution environment that uses the file system as its
primary interface.

## The idea

A graph is a directory tree: every node is a directory, its operation and
attributes are files, its inputs are links to other nodes. So the usual tools
(`ls`, `cat`, `grep`, `find`) are enough to look into a graph.

For `y = x * w`:

```
nodes/y/def          the whole node as one text
nodes/y/op           Mul
nodes/y/attrs/T      float
nodes/y/inputs/0     -> ../../x
```

## Status

An early prototype. The file system is read-only, the graph is an example made
up in the code, and nothing is executed. TensorFlow is installed in the image,
but the code does not use it yet.

## Try it

You need Docker: FUSE exists on Linux only, so tfvfs runs in a container.

```bash
docker compose run --rm tfvfs
```

In the container:

```bash
tool/mount.sh
```
```bash
cat /tmp/vfs/nodes/y/def
```
```bash
tool/umount.sh
```

## Development

Start at [CONTRIBUTING.md](CONTRIBUTING.md).
