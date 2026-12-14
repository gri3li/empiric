// The messages of a command on stderr, one format for empiric and empiricd:
//
//   empiricd: write /nodes/e.pbtxt: 1:5: Message type ... has no field ...
//   empiricd: warning: the graph is read-only: ...
//   empiricd: mounted example/mul.pbtxt at /mnt/graph       (with -v)
//
// and how many of them there are, by -v: errors and warnings always, what is
// done with -v, the warnings of TensorFlow too with -vv, everything with -vvv.

#pragma once

#include <string>

namespace empiric::log {

// The levels of -v: 0 without it.
inline constexpr int kDone = 1; // -v: what is done
inline constexpr int kTensorFlow = 2; // -vv: the warnings of TensorFlow too
inline constexpr int kDebug = 3; // -vvv: every request, all the logs of TensorFlow

// Sets the name of the command and the level, before TensorFlow logs
// anything. The logs of TensorFlow follow it: FATAL only without -v, ERROR
// with -v, WARNING with -vv, all with -vvv.
void Setup(const std::string& name, int level);

// Whether messages of `level` are printed.
bool Enabled(int level);

// "<program>: <message>", the message whole: an error of TensorFlow may have
// lines, and its first may say only where it came from.
void Error(const std::string& message);

// "<program>: warning: <message>".
void Warning(const std::string& message);

// "<program>: <message>" at `level` or more.
void Info(int level, const std::string& message);

} // namespace empiric::log
