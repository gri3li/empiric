// The messages of a command on stderr: of the command itself, of TensorFlow,
// of gRPC in it and of FUSE, in one format. empiricd, a daemon, writes the time,
// its pid and columns, so that the lines of two of them in one log tell apart:
//
//   2026-12-15 14:03:07.123 [28566]   INFO    EMPIRICD   mounted at /mnt/graph, ...
//   2026-12-15 14:03:09.530 [28566]   ERROR   EMPIRICD   write /nodes/e.pbtxt: ...
//   2026-12-15 14:03:11.002 [28566]   WARNING TENSORFLOW From /job:localhost/...:
//                                                        Out of range: End of sequence
//
// empiric, a command line, writes them short, in small letters, the level
// only when it is not INFO or DEBUG:
//
//   empiric: run y on grpc://localhost:1561
//   empiric error: open session at grpc://localhost:1561: ...
//
// How many of them there are goes by -v, the same for every scope: FATAL and
// ERROR always, WARNING with -v, INFO with -vv, DEBUG with -vvv.

#pragma once

#include <string>
#include <string_view>

namespace empiric::log {

// Who writes a message: the command itself (EMPIRICD or EMPIRIC), TensorFlow,
// gRPC in TensorFlow, FUSE.
enum class Scope { kCommand, kTensorFlow, kGrpc, kFuse };

// How bad it is: the name is printed as is, in capitals. Each -v shows one
// more level: kWarning with -v, kInfo with -vv, kDebug with -vvv. kNote is
// of the command itself, what it tells the person who ran it, as that a
// mount is up already: always shown, as an error, but not one.
enum class Level { kFatal, kError, kNote, kWarning, kInfo, kDebug };

// The line with the time and columns, for empiricd; the short one, for empiric.
enum class Format { kDaemon, kCommandLine };

// Sets the scope of the command ("EMPIRICD"), the count of -v the format and
// whether stderr takes colors, before TensorFlow logs anything. From then on the logs of TensorFlow and
// gRPC come here, not to stderr of absl, by the same levels; -vvv turns on
// VLOG(1) of TensorFlow, as DEBUG. Once a process.
void Setup(const std::string& command, int verbosity, Format format, bool colors = false);

// Whether messages of `level` are printed with this -v.
bool Shown(Level level);

// Prints one message of `scope`, if Shown(level). A message of more lines
// keeps them, under its first in the format of empiricd.
void Write(Scope scope, Level level, std::string_view message);

// The messages of the command itself. An error is printed whole: one of
// TensorFlow may have lines, and its first may say only where it came from.
void Error(const std::string& message);
void Note(const std::string& message);
void Warning(const std::string& message);
void Info(const std::string& message);
void Debug(const std::string& message);

} // namespace empiric::log
