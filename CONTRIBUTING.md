# Contributing

The entry point to the development of the project. The rules of a directory are
in its `README.md`.

## Where things are

| Path | What is there |
|---|---|
| [src/cmd/](src/cmd/README.md) | the commands, a directory per command |
| [src/lib/](src/lib/README.md) | the modules the commands share |
| [tool/](tool/README.md) | scripts: dependencies, mounting, a shell |
| `example/` | graphs to try |
| `Makefile` | the build |
| `compile_flags.txt` | the compiler flags, for `make` and `clangd` |
| `Dockerfile`, `compose.yaml` | the image and what its container needs |
| `build/` | what was built, not in git |

## Environment

FUSE exists on Linux only, so the code is built and run in a container:

```bash
docker compose run --rm tfvfs
```

TensorBoard, at http://localhost:6006 on the host:

```bash
docker compose run --rm --service-ports tfvfs tensorboard --logdir runs --host 0.0.0.0
```

Without Docker, on Debian 13 or a system close to it, install `make` first,
then the dependencies:

```bash
tool/deps.sh
```

`requirements.system` has the system packages, one per line, without comments;
`requirements.txt` has the Python ones, which go into `.venv/`.

## Build

`make` lists the targets:

```bash
make build
```

The commands appear in `build/bin/`. `compile_flags.txt` takes one flag per
line, without comments.

TensorFlow comes from its Python package: `make` links `build/tensorflow` to
it. `clangd` finds the headers of TensorFlow after the first `make build`.
Without Docker, name the Python of the package:

```bash
make build PYTHON=.venv/bin/python3
```

## Code

Follow the existing code: C++17, 4 spaces, `PascalCase` functions and types,
`kName` constants, `g_name` globals. Modules are in `namespace tfvfs`, the
private code of a file in an unnamed namespace. A build must give no warnings.

## Notes

- `compose.yaml` gives the container `/dev/fuse` and `SYS_ADMIN`, which weakens
  its isolation: run only your own code in it.
- A mount is seen inside its container only.
- Editors and IDEs are personal: their images and settings go in
  `.devcontainer/`, which git ignores.
