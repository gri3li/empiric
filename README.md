# Tensorflow Virtual Filesystem

A computational graph execution environment that uses the file system as its primary interface

```
nodes/y/def          the whole node as one text
nodes/y/op           Mul
nodes/y/attrs/T      float
nodes/y/inputs/0     -> ../../x
```

## Work

FUSE exists on Linux only, so the code is built and run in a container:
`Dockerfile` makes the image, `compose.yaml` has what it needs at run time.

```bash
docker compose run --rm tfvfs
```

In the container:

```bash
make build
```
```bash
tool/mount.sh && ls /tmp/vfs/nodes
```
```bash
tool/umount.sh
```

TensorBoard, at http://localhost:6006 on the host:

```bash
docker compose run --rm --service-ports tfvfs tensorboard --logdir runs --host 0.0.0.0
```

## Without Docker

On Debian 13 or a system close to it. Install `make` first, then:

```bash
tool/deps.sh
```
```bash
make build
```

`requirements.system` has the system packages, one per line, without comments;
`requirements.txt` has the Python ones, which go into `.venv/`.

## Layout

`make` builds: `build`, `install`, `clean`. The other tasks are scripts in
`tool/`, each with its usage at the top:

```
tool/deps.sh      install the dependencies without Docker
tool/mount.sh     build and mount
tool/umount.sh    unmount
tool/shell.sh     open a shell in a container, from the host
```

## Notes

- `compose.yaml` gives the container `/dev/fuse` and `SYS_ADMIN`, which weakens
  its isolation: run only your own code in it.
- A mount is seen inside its container only.
- Editors and IDEs are personal: their images and settings go in
  `.devcontainer/`, which git ignores.
