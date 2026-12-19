#include "log/log.h"

#include <algorithm>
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
#include "style/style.h"

namespace empiric::log {
namespace {

// What Setup() sets; before it, the short format of empiric.
struct State {
    std::string command = "EMPIRIC";
    int verbosity = 0;
    Format format = Format::kCommandLine;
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

// The prefix of a line of empiric, "EMPIRIC ERROR", in the color of its level
// when stderr takes colors: an error red, a warning yellow.
std::string Prefix(Scope scope, Level level) {
    if (level == Level::kInfo || level == Level::kDebug) {
        return ScopeName(scope);
    }
    const style::Role role = level == Level::kWarning ? style::Role::kWarning : style::Role::kError;
    return style::Paint(style::Stream::kErr, role, ScopeName(scope) + " " + LevelName(level));
}

// The message with each "hint:" that starts a line in the color of a hint.
std::string Hinted(std::string_view message) {
    constexpr std::string_view kHint = "hint:";
    std::string text;
    for (std::size_t start = 0;;) {
        const std::size_t end = message.find('\n', start);
        const std::string_view line = message.substr(start, end - start);
        if (line.starts_with(kHint)) {
            text += style::Paint(style::Stream::kErr, style::Role::kHint, kHint);
            text += line.substr(kHint.size());
        } else {
            text += line;
        }
        if (end == std::string_view::npos) {
            return text;
        }
        text += '\n';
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

void Setup(const std::string& command, int verbosity, Format format) {
    state = {command, verbosity, format};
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
        text = Prefix(scope, level);
        text += ": ";
        text += Hinted(message);
        text += '\n';
    }
    // One write: the messages of two threads do not mix.
    std::fwrite(text.data(), 1, text.size(), stderr);
}

void Error(const std::string& message) {
    Write(Scope::kCommand, Level::kError, message);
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
