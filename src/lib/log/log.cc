#include "log/log.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <string>
#include <string_view>
#include <unistd.h>

#include "absl/base/log_severity.h"
#include "absl/log/globals.h"
#include "absl/log/internal/globals.h"
#include "absl/log/log_entry.h"
#include "absl/log/log_sink.h"
#include "absl/log/log_sink_registry.h"
#include "inner/text/colorizer.h"

namespace empiric::log {
namespace {

// What Setup() sets; before it, the short format of empiric.
struct State {
    std::string command = "EMPIRIC";
    int verbosity = 0;
    Format format = Format::kCommandLine;
    bool colors = false;
};

State state;

// The widths of the columns of empiricd: "2026-12-15 14:03:07.123 ", the pid
// of 7 digits in brackets, as Linux has at most 4194304, the longest level,
// WARNING, and the longest scope, TENSORFLOW.
constexpr std::size_t kTimeWidth = 23;
constexpr std::size_t kPidWidth = 9;
constexpr std::size_t kLevelWidth = 7;
constexpr std::size_t kScopeWidth = 10;

std::string ScopeName(Scope scope) {
    switch (scope) {
        case Scope::kCommand:
            return state.command;
        case Scope::kTensorFlow:
            return "TENSORFLOW";
        case Scope::kGrpc:
            return "GRPC";
        case Scope::kFuse:
            return "FUSE";
    }
    return "";
}

std::string LevelName(Level level) {
    switch (level) {
        case Level::kFatal:
            return "FATAL";
        case Level::kError:
            return "ERROR";
        case Level::kNote:
            return "NOTE";
        case Level::kWarning:
            return "WARNING";
        case Level::kInfo:
            return "INFO";
        case Level::kDebug:
            return "DEBUG";
    }
    return "";
}

// "2026-12-15 14:03:07.123", local time.
std::string Now() {
    const auto now = std::chrono::system_clock::now();
    const std::time_t seconds = std::chrono::system_clock::to_time_t(now);
    const auto milliseconds =
        std::chrono::duration_cast<std::chrono::milliseconds>(now.time_since_epoch()).count() %
        1000;
    std::tm local{};
    localtime_r(&seconds, &local);
    char text[32];
    const std::size_t size = std::strftime(text, sizeof(text), "%Y-%m-%d %H:%M:%S", &local);
    std::snprintf(text + size, sizeof(text) - size, ".%03d", static_cast<int>(milliseconds));
    return text;
}

// A line of empiric, "empiric error: ...", with the lines after it: the scope
// and the level in small letters, as of git and gcc, and in the color of its
// level when stderr takes colors: an error red, a warning yellow, each line
// whole, a note none; a line of "hint:" in the color of a hint. INFO and
// DEBUG have no level and no color.
std::string Painted(Scope scope, Level level, std::string_view message) {
    std::string text = ScopeName(scope);
    const bool plain = level == Level::kInfo || level == Level::kDebug;
    if (!plain) {
        text += " " + LevelName(level);
    }
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    text += ": ";
    if (plain) {
        text += message;
        return text;
    }
    const inner::text::Colorizer colorizer(state.colors);
    using Role = inner::text::Colorizer::Role;
    const Role role = level == Level::kWarning ? Role::kWarning : Role::kError;
    std::string painted;
    // A line at a time: a pager such as less -R resets the color at a line end.
    for (std::size_t start = 0;;) {
        const std::size_t end = message.find('\n', start);
        text += message.substr(start, end - start);
        if (text.starts_with("hint:")) {
            painted += colorizer.Colorize(Role::kHint, text);
        } else if (level == Level::kNote) {
            painted += text; // nothing wrong: no color
        } else {
            painted += colorizer.Colorize(role, text);
        }
        if (end == std::string_view::npos) {
            return painted;
        }
        painted += '\n';
        text.clear();
        start = end + 1;
    }
}

std::string Padded(std::string text, std::size_t width) {
    text.resize(std::max(width, text.size()), ' ');
    return text;
}

// The logs of TensorFlow, and of gRPC in it, which absl passes on: its own
// sink to stderr gets none of them (Setup).
class TensorFlowSink final : public absl::LogSink {
public:
    void Send(const absl::LogEntry& entry) override {
        // gRPC is built into TensorFlow from its own sources.
        const Scope scope = entry.source_filename().starts_with("external/grpc/")
            ? Scope::kGrpc
            : Scope::kTensorFlow;
        Level level = Level::kInfo;
        switch (entry.log_severity()) {
            case absl::LogSeverity::kFatal:
                level = Level::kFatal;
                break;
            case absl::LogSeverity::kError:
                level = Level::kError;
                break;
            case absl::LogSeverity::kWarning:
                level = Level::kWarning;
                break;
            case absl::LogSeverity::kInfo:
                // VLOG(n) comes as INFO with a verbosity.
                level = entry.verbosity() >= 0 ? Level::kDebug : Level::kInfo;
                break;
        }
        Write(
            scope,
            level,
            std::string_view(entry.text_message().data(), entry.text_message().size())
        );
    }
};

} // namespace

void Setup(const std::string& command, int verbosity, Format format, bool colors) {
    state = {command, verbosity, format, colors};
    // TensorFlow logs through absl, which read TF_CPP_MIN_LOG_LEVEL when the
    // library was loaded: its level is set here, on absl itself. What passes
    // goes to our sink alone: the sink of absl to stderr takes nothing once
    // absl is initialized (absl::InitializeLog(), which TensorFlow does not
    // export, is this and a time zone that is not used here).
    absl::SetMinLogLevel(
        Shown(Level::kInfo)          ? absl::LogSeverityAtLeast::kInfo
            : Shown(Level::kWarning) ? absl::LogSeverityAtLeast::kWarning
                                     : absl::LogSeverityAtLeast::kError
    );
    absl::SetGlobalVLogLevel(Shown(Level::kDebug) ? 1 : 0);
    absl::SetStderrThreshold(absl::LogSeverityAtLeast::kInfinity);
    absl::log_internal::SetInitialized();
    static TensorFlowSink sink;
    static const bool added = (absl::AddLogSink(&sink), true);
    (void)added;
}

bool Shown(Level level) {
    switch (level) {
        case Level::kFatal:
        case Level::kError:
        case Level::kNote:
            return true;
        case Level::kWarning:
            return state.verbosity >= 1;
        case Level::kInfo:
            return state.verbosity >= 2;
        case Level::kDebug:
            return state.verbosity >= 3;
    }
    return true;
}

void Write(Scope scope, Level level, std::string_view message) {
    if (!Shown(level)) {
        return;
    }
    while (!message.empty() && message.back() == '\n') {
        message.remove_suffix(1);
    }
    std::string text;
    if (state.format == Format::kDaemon) {
        // The pid tells the lines of two empiricd in one log apart.
        text = Now() + " " + Padded("[" + std::to_string(getpid()) + "]", kPidWidth) + " " +
            Padded(LevelName(level), kLevelWidth) + " " + Padded(ScopeName(scope), kScopeWidth) +
            " ";
        // The next lines start under the first.
        const std::string indent(
            kTimeWidth + 1 + kPidWidth + 1 + kLevelWidth + 1 + kScopeWidth + 1,
            ' '
        );
        for (std::size_t start = 0;;) {
            const std::size_t end = message.find('\n', start);
            text += message.substr(start, end - start);
            text += '\n';
            if (end == std::string_view::npos) {
                break;
            }
            start = end + 1;
            text += indent;
        }
    } else {
        text = Painted(scope, level, message);
        text += '\n';
    }
    // One write: the messages of two threads do not mix.
    std::fwrite(text.data(), 1, text.size(), stderr);
}

void Error(const std::string& message) {
    Write(Scope::kCommand, Level::kError, message);
}

void Note(const std::string& message) {
    Write(Scope::kCommand, Level::kNote, message);
}

void Warning(const std::string& message) {
    Write(Scope::kCommand, Level::kWarning, message);
}

void Info(const std::string& message) {
    Write(Scope::kCommand, Level::kInfo, message);
}

void Debug(const std::string& message) {
    Write(Scope::kCommand, Level::kDebug, message);
}

} // namespace empiric::log
