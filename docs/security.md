# Security

empiric is an early prototype for working with TensorFlow graphs on your own
machine. It is not designed to be exposed to untrusted networks or users.
Please read the threat model below before you change the defaults.

## Reporting a vulnerability

Please do not open a public issue for a security problem. Report it
privately through GitHub: the **Security** tab of the repository, then
**Report a vulnerability**. Include the version (`empiric --version`), the
steps to reproduce, and what an attacker could do.

Only the latest release is supported: fixes go into the next version.

## Threat model

### The TensorFlow server has no authentication

Each mount runs a TensorFlow gRPC server (`grpc://127.0.0.1:1561` by default).
Anyone who can connect to it can run **any** TensorFlow op with the rights of
the user who started empiricd, including reading and writing files. In
practice, access to the port is equivalent to running code as that user.

- By default the server listens on **loopback only**. Other users of the same
  machine can still connect to loopback, so do not run empiricd on a shared
  machine with graphs or files you need to protect.
- `--listen 0.0.0.0` (or any non-loopback address) exposes the server to the
  network. Use it only inside an isolated container or network, for example to
  reach the server from the host through a published port bound to
  `127.0.0.1`.
- TensorFlow itself always binds all interfaces; empiricd replaces its
  `bind()` to enforce `--listen`. The `tests/listen-*.test.sh` tests check this,
  so a TensorFlow upgrade that binds differently makes the tests fail instead
  of silently opening the server.

### TensorBoard has no authentication

`empiric board up` starts TensorBoard on `127.0.0.1:6006` by default. It shows
everything in the graph's logdir, including Debugger V2 dumps of tensor
values. The same loopback caveat applies, and `--listen 0.0.0.0` exposes it to
the network.

### Graphs are code

A graph file is a program. Mounting a graph only parses it, but
running a node (`empiric node run`, or executing a node file through its
shebang) runs its ops on the server, and ops can read and write files. Treat a
graph from an untrusted source like an untrusted script: read it before you run
anything from it.

### A library of custom ops is code

`--op-library` loads a `.so` into empiricd and into each `empiric` command on
the mount, where it runs with your rights. Load only libraries you trust.
`empiric` loads those of `.empiric/ops/` only from a mount of empiricd
in the table of mounts, never from a directory that merely looks like one.

### The containers are not a sandbox

The container of [Install](install.md#docker) and that of
[CONTRIBUTING.md](../CONTRIBUTING.md) get `/dev/fuse` and the `SYS_ADMIN`
capability, which FUSE needs, and no AppArmor profile, which would refuse the mount.
This weakens their isolation from the host. Run only code and graphs you trust in them.

## Out of scope

- Anything that requires access to the server or TensorBoard port, when the
  defaults (loopback) are kept and the machine is not shared: this is the
  intended design.
- Vulnerabilities in TensorFlow, TensorBoard, gRPC or libfuse themselves:
  please report them to those projects. Reports about how empiric uses them
  are welcome.
