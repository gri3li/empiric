# src/lib/log/

## Purpose

Messages on stderr from a command, from TensorFlow, from the gRPC inside it,
and from FUSE, all in one format, and how many of them are shown, set by `-v`.

## Rules

- A message has a level, `FATAL`, `ERROR`, `NOTE`, `WARNING`, `INFO` or
  `DEBUG`, and a scope: the command (`EMPIRICD`, `EMPIRIC`), `TENSORFLOW`,
  `GRPC`, `FUSE`. In an empiricd log both are uppercase, each in its own
  column; on the empiric command line they are lowercase, as in git and gcc.
- empiricd, being a daemon, writes the local time, its pid and columns: the
  pid in brackets 9 characters wide, the level 7, the scope 10; continuation
  lines of a message start under its first line. Every empiricd started by
  `empiric mount up` writes to the same log, and the pid tells their lines
  apart, as in syslog:

  ```
  2026-12-15 14:03:07.123 [28566]   INFO    EMPIRICD   mounted at /mnt/graph, server grpc://127.0.0.1:1561
  2026-12-15 14:03:09.530 [28566]   ERROR   EMPIRICD   write /nodes/e.pbtxt: 1:5: ...
  2026-12-15 14:03:11.002 [28612]   ERROR   GRPC       Failed to add port to server: ...
  ```

  empiric, being a command-line tool, writes them briefly and shows the level
  only when it is not INFO or DEBUG: `empiric: run y on ...`,
  `empiric error: run: ...`, `tensorflow warning: ...`. One colon per line.
- On a terminal, depending on empiric's `--color`
  ([ColorMode](../../inner/text/color_mode.h)), an empiric error is red and a warning
  yellow, in full, one line at a time, since a pager resets color at the end
  of a line; a `hint:` line is cyan. empiricd never uses color: it writes to a
  log.
- An error says what failed and why: `write /nodes/e.pbtxt: 1:5: ...`. It is
  printed in full: a TensorFlow error may span several lines, and its first
  line may say only where it came from (`From /job:localhost/...:`).
- Each `-v` shows one more level, the same for every scope, so `--help` can
  describe it in one line (`-v WARNING, -vv INFO, -vvv DEBUG`): FATAL and
  ERROR always, WARNING with `-v`, INFO (what is being done) with `-vv`, DEBUG
  with `-vvv`, such as FUSE requests in empiricd and TensorFlow's `VLOG(1)`.
  `Shown(level)` tells whether a level is shown.
- `Setup()` sets the command's scope, the level, the format and whether
  stderr takes colors once the command line is parsed, before TensorFlow logs anything. TensorFlow logs
  through absl, which reads `TF_CPP_MIN_LOG_LEVEL` when the library is loaded,
  before `main()`, so the level is set on absl itself, using the same levels
  (`absl::SetMinLogLevel`, plus `absl::SetGlobalVLogLevel(1)` with `-vvv`).
  Messages that pass go to our own sink (`absl::AddLogSink`), and absl writes
  nothing to stderr itself: its stderr threshold is set out of reach, and absl
  is marked as initialized (`log_internal::SetInitialized()`, which is what
  `absl::InitializeLog()` does; TensorFlow does not export the latter).
- An absl message from a file under `external/grpc/` gets the `GRPC` scope;
  everything else gets `TENSORFLOW`. `VLOG` messages come out as `DEBUG`.
- `NOTE` is used only by the command itself, for something it tells the user
  that is not a problem, such as a mount already being up or a guessed type.
  It is always shown, like an error, and has no color; a `hint:` in it is
  cyan, as in an error. A note always goes through `Note()`, never through a
  `fprintf` of its own, so every message on stderr has the same form.
- `Write()` prints a message if its level is shown: a command's messages go
  through `Error()`, `Note()`, `Warning()`, `Info()`, `Debug()`, and FUSE
  messages through empiricd's `daemon::FuseLogRouter`.
- No lock: each message is a single `fwrite`, which does not interleave with
  another.
