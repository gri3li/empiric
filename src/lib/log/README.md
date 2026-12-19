# src/lib/log/

## Purpose

The messages on stderr of a command, of TensorFlow, of gRPC in it and of FUSE,
in one format, and how many of them there are, by `-v`.

## Rules

- A message has a level, `FATAL`, `ERROR`, `NOTE`, `WARNING`, `INFO` or
  `DEBUG`, and a scope: the command (`EMPIRICD`, `EMPIRIC`), `TENSORFLOW`,
  `GRPC`, `FUSE`.
  Both in capitals in a log of empiricd, a column each; in small letters on
  the command line of empiric, as git and gcc.
- empiricd, a daemon, writes the local time, its pid and columns: the pid in
  brackets 9 wide, the level 7, the scope 10; the next lines of a message
  start under its first. Every empiricd of `empiric mount up` writes to one
  log, and the pid tells their lines apart, as in syslog:

  ```
  2026-12-15 14:03:07.123 [28566]   INFO    EMPIRICD   mounted at /mnt/graph, server grpc://127.0.0.1:1561
  2026-12-15 14:03:09.530 [28566]   ERROR   EMPIRICD   write /nodes/e.pbtxt: 1:5: ...
  2026-12-15 14:03:11.002 [28612]   ERROR   GRPC       Failed to add port to server: ...
  ```

  empiric, a command line, writes them short, the level only for what is not
  INFO or DEBUG: `empiric: run y on ...`, `empiric error: run: ...`,
  `tensorflow warning: ...`. One colon a line.
- On a terminal, by `--color` of empiric
  ([style/](../style/README.md)), an error of empiric is red and a warning
  yellow, whole, a line at a time, as a pager resets the color at a line end;
  a line of `hint:` is cyan. empiricd never colors: it writes to a log.
- An error names what failed and why: `write /nodes/e.pbtxt: 1:5: ...`. It is
  printed whole: an error of TensorFlow may have more lines, and its first may
  say only where it came from (`From /job:localhost/...:`).
- Each `-v` shows one more level, the same for every scope, so that `--help`
  says it in a line (`-v WARNING, -vv INFO, -vvv DEBUG`): FATAL and ERROR
  always, WARNING with `-v`, INFO, what is done, with `-vv`, DEBUG with
  `-vvv`, such as the requests of FUSE in empiricd and `VLOG(1)` of
  TensorFlow. `Shown(level)` says it.
- `Setup()` sets the scope of the command, the level and the format once the
  command line is parsed, before TensorFlow logs anything. TensorFlow logs
  through absl, which reads `TF_CPP_MIN_LOG_LEVEL` when the library is loaded,
  before `main()`: so the level is set on absl itself, by the
  same levels (`absl::SetMinLogLevel`, and `absl::SetGlobalVLogLevel(1)` with
  `-vvv`). What passes goes to a sink of ours (`absl::AddLogSink`), and absl
  writes nothing to stderr itself: its threshold is out of reach and absl is
  marked initialized (`log_internal::SetInitialized()`, what
  `absl::InitializeLog()` does, which TensorFlow does not export).
- A log of absl from a file under `external/grpc/` is of `GRPC`, the rest of
  `TENSORFLOW`. `VLOG` comes as `DEBUG`.
- `NOTE` is of the command itself only: what it tells the person who ran
  it and that is not wrong, as that a mount is up already, or that a type is
  guessed. Always shown, as an error, and of no color; a `hint:` in it is
  cyan, as in an error. A note goes through `Note()`, never a `fprintf` of
  its own, so that every message on stderr has one form.
- `Write()` prints a message if its level is shown: of the command through
  `Error()`, `Note()`, `Warning()`, `Info()`, `Debug()`, of FUSE through
  `LogOfFuse()` of empiricd.
- No lock: a message is one `fwrite`, which does not mix it with another.
