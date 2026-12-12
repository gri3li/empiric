# Scripts

The tasks that are not a build. Run them from any directory.

| Script | Where to run | What it does |
|---|---|---|
| `deps.sh [system\|python]` | Debian or Ubuntu, without Docker | installs the dependencies |
| `mount.sh [graph [dir]]` | the container or Linux | builds and runs `tfvfsd` in the foreground with `graph` at `dir`: `example/mul.pbtxt` at `/tmp/vfs` by default |
| `umount.sh [dir]` | the container or Linux | unmounts, and `tfvfsd` exits |
| `shell.sh [service]` | the host | opens a shell in a container, `tfvfs` by default |

## Rules

- POSIX `sh` with `set -eu`.
- The usage is in a comment at the top.
- A script that needs files of the project goes to its root first:
  `cd "$(dirname "$0")/.."`.
