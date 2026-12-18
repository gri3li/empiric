#src / lib / endpoint /

## Purpose

An address to listen at, as `--listen` gives it, for empiricd and for
TensorBoard alike: one syntax and one check of a port in use. For
[empiricd](../../cmd/empiricd/README.md) and `empiric mount up` and
`empiric board up` of [empiric](../../cmd/empiric/README.md).

## Rules

- `--listen` is `<host>:<port>`, `<host>` or `:<port>`; a part that is not
  there is of the default of the command: `0.0.0.0` listens at all the
  interfaces at the port by default, `:1562` at the host by default at 1562.
- A host is numeric, IPv4 or IPv6, one of IPv6 in brackets: `[::1]:1561`,
  `[::]`. A name such as `localhost` is not one: what it means depends on the
  machine. A number alone is a host that is not one, and the error says that
  a port alone is `:<port>`.
- A port in use is an error, never a port picked in its place: the address
  stays the one asked, and a restart gets the same. The error names the
  process that holds it, when it is of this user (`Holder()`, by
  `/proc/net/tcp` and the sockets in `/proc/<pid>/fd`), and its `hint:` gives
  the next free port, for a command to run as it is:

  ```
  127.0.0.1:1561 is in use by empiricd 1234
  hint: --listen 127.0.0.1:1562 is free
  ```

- `Free()` binds as a server does, with `SO_REUSEADDR`: a socket in
  `TIME_WAIT` after a server ended does not hold the port.
- `Answers()` is whether a server answers at an address now, a socket that
  connects, at the loopback for all the interfaces: for a command that starts
  a server in the background and waits for it, as `empiric board up`.
- An error of `Parse()` throws `std::invalid_argument`, the text first.
