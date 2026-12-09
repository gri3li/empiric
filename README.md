# tfvfs

A graph as a read-only file system, a directory per node. A prototype: the
graph is made up (`y = x * w`), no TensorFlow yet.

```
nodes/y/def          the whole node as one text
nodes/y/op           Mul
nodes/y/attrs/T      float
nodes/y/inputs/0     -> ../../x
```

## Work

FUSE exists on Linux only, so the code is built and run in the dev container
(`.devcontainer/`): open the folder in CLion as a Dev Container. It runs with
`--device /dev/fuse --cap-add SYS_ADMIN`, which weakens the isolation of the
container: run only your own code in it. The mount is seen inside the
container only.

In the container:

```bash
cmake -B build -G Ninja && cmake --build build
```
```bash
mkdir -p /tmp/vfs && build/tfvfs /tmp/vfs && ls /tmp/vfs/nodes
```
```bash
fusermount3 -u /tmp/vfs
```

`make` builds `./tfvfs` too, without CMake.
