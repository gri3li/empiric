// The messages of a command on stderr: of the command itself, of TensorFlow, of
// gRPC in it and of FUSE, in one format. empiricd, a daemon, writes the time,
// its pid and columns, so that the lines of two of them in one log tell apart:
//
//   2026-12-15 14:03:07.123 [28566]   INFO    EMPIRICD   mounted at /mnt/graph, ...
//   2026-12-15 14:03:09.530 [28566]   ERROR   EMPIRICD   write /nodes/e.pbtxt: ...
//   2026-12-15 14:03:11.002 [28566]   WARNING TENSORFLOW From /job:localhost/...:
//                                                        Out of range: End of sequence
//
// empiric, a command line, writes them short, in small letters, the level only
// when it is not INFO or DEBUG, one colon a line, as git and gcc:
//
//   empiric: run y on grpc://localhost:1561
//   empiric error: open session at grpc://localhost:1561: ...
//
// Where stderr takes colors, an error is red and a warning yellow, each line
// whole, since a pager resets the color at a line end, and a line of "hint:"
// is cyan.
//
// How many there are goes by -v, the same for every scope: FATAL, ERROR and
// NOTE always, WARNING with -v, INFO, what is being done, with -vv, DEBUG with
// -vvv. An error says what failed and why, whole: one of TensorFlow may have
// lines, and its first may say only where it came from. A note is what the
// command tells the person who ran it that is not wrong, such as that a mount
// is up already.

#pragma once

#include <cstddef>
#include <string>
#include <string_view>

namespace empiric::inner::log {

    class Logger {
      public:
        // Who writes a message: the command itself (EMPIRICD or EMPIRIC),
        // TensorFlow, gRPC in TensorFlow, FUSE.
        enum class Scope { kCommand, kTensorFlow, kGrpc, kFuse };

        // How bad it is: the name is printed as is, in capitals.
        enum class Level { kFatal, kError, kNote, kWarning, kInfo, kDebug };

        // The line with the time and columns, for empiricd; the short one, for
        // empiric.
        enum class Format { kDaemon, kCommandLine };

        // Sets the scope of the command ("EMPIRICD"), the count of -v, the format
        // and whether stderr takes colors, once the command line is parsed. Before
        // it, the short format of empiric, with no colors.
        void Setup(const std::string& command, int verbosity, Format format, bool colors = false);

        // Whether messages of `level` are printed with this -v.
        bool Shown(Level level) const;

        // Prints one message of `scope`, if Shown(level). A message of more lines
        // keeps them, under its first in the format of empiricd. No lock: it is one
        // write, so the messages of two threads do not mix.
        void Write(Scope scope, Level level, std::string_view message) const;

        // The messages of the command itself.
        void Error(const std::string& message) const;
        void Note(const std::string& message) const;
        void Warning(const std::string& message) const;
        void Info(const std::string& message) const;
        void Debug(const std::string& message) const;

      private:
        // The widths of the columns of empiricd: "2026-12-15 14:03:07.123 ", the
        // pid of 7 digits in brackets, as Linux has at most 4194304, the longest
        // level, WARNING, and the longest scope, TENSORFLOW.
        static constexpr std::size_t kTimeWidth = 23;
        static constexpr std::size_t kPidWidth = 9;
        static constexpr std::size_t kLevelWidth = 7;
        static constexpr std::size_t kScopeWidth = 10;

        std::string ScopeName(Scope scope) const;

        static std::string LevelName(Level level);

        // "2026-12-15 14:03:07.123", local time.
        static std::string Now();

        // A line of empiric, "empiric error: ...", with the lines after it.
        std::string Painted(Scope scope, Level level, std::string_view message) const;

        static std::string Padded(std::string text, std::size_t width);

        std::string command_ = "EMPIRIC";
        int verbosity_ = 0;
        Format format_ = Format::kCommandLine;
        bool colors_ = false;
    };

}
