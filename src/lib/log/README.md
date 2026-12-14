# src/lib/log/

## Purpose

The messages of a command on stderr, in one format for empiric and empiricd,
and how many of them there are, by `-v`.

## Rules

- One line a message: `<command>: <message>`, `<command>: warning:
  <message>`. An error names what failed and why: `write /nodes/e.pbtxt: 1:5:
  ...`. It is printed whole: an error of TensorFlow may have more lines, and
  its first may say only where it came from (`From /job:localhost/...:`).
- The levels: errors and warnings always; `kDone` (`-v`) what is done;
  `kTensorFlow` (`-vv`) the warnings of TensorFlow too; `kDebug` (`-vvv`) all
  the logs of TensorFlow, and what a command adds for debugging, such as the
  requests of FUSE in empiricd.
- `Setup()` sets the name and the level once the command line is parsed,
  before TensorFlow logs anything. TensorFlow logs through absl, which reads
  `TF_CPP_MIN_LOG_LEVEL` when the library is loaded, before `main()`: so the
  level is set on absl itself (`absl::SetMinLogLevel`,
  `absl::SetStderrThreshold`), FATAL only without `-v`, ERROR with `-v`,
  WARNING with `-vv`, all with `-vvv`.
- No lock: the messages of two threads are each one `fprintf`, which does not
  mix them.
