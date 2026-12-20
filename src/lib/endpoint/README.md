# src/lib/endpoint/

## Purpose

An address to listen on, as given by `--listen`, for both empiricd and
TensorBoard: one syntax and one check for a port in use. Used by
[empiricd](../../cmd/empiricd/README.md) and by `empiric mount up` and
`empiric board up` of [empiric](../../cmd/empiric/README.md).

## Rules

- `--listen` is `<host>:<port>`, `<host>` or `:<port>`; a missing part comes
  from the command's default: `0.0.0.0` listens on all interfaces on the
  default port, and `:1562` listens on the default host on port 1562.
- A host is numeric, IPv4 or IPv6, with IPv6 in brackets: `[::1]:1561`,
  `[::]`. A name such as `localhost` is not accepted: what it resolves to
  depends on the machine. A bare number is not a valid host, and the error
  says that a port alone is written `:<port>`.
- A port in use is an error; another port is never picked instead, so the
  address stays the one requested and a restart gets the same one. The error
  names the process holding the port if it belongs to the current user
  (`Holder()`, using `/proc/net/tcp` and the sockets in `/proc/<pid>/fd`), and
  its `hint:` suggests the next free port, ready to use as is:

  ```
  127.0.0.1:1561 is in use by empiricd 1234
  hint: --listen 127.0.0.1:1562 is free
  ```

- `Free()` binds the way a server does, with `SO_REUSEADDR`, so a socket in
  `TIME_WAIT` left by a stopped server does not count as holding the port.
- `Answers()` tells whether a server is answering at an address right now, by
  connecting a socket (to loopback for an all-interfaces address). It is for a
  command that starts a server in the background and waits for it, such as
  `empiric board up`.
- `Parse()` errors throw `std::invalid_argument`, starting with the given
  text.
