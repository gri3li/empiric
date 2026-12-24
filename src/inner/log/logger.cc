#include "inner/log/logger.h"

#include <algorithm>
#include <cctype>
#include <chrono>
#include <cstdio>
#include <ctime>
#include <unistd.h>

#include "inner/text/colorizer.h"

namespace empiric::inner::log {

    void Logger::Setup(const std::string& command, int verbosity, Format format, bool colors) {
        command_ = command;
        verbosity_ = verbosity;
        format_ = format;
        colors_ = colors;
    }

    bool Logger::Shown(Level level) const {
        switch (level) {
            case Level::kFatal:
            case Level::kError:
            case Level::kNote:
                return true;
            case Level::kWarning:
                return verbosity_ >= 1;
            case Level::kInfo:
                return verbosity_ >= 2;
            case Level::kDebug:
                return verbosity_ >= 3;
        }

        return true;
    }

    void Logger::Write(Scope scope, Level level, std::string_view message) const {
        if (!Shown(level)) {
            return;
        }
        while (!message.empty() && message.back() == '\n') {
            message.remove_suffix(1);
        }
        std::string text;
        if (format_ == Format::kDaemon) {
            // The pid tells the lines of two empiricd in one log apart.
            text = Now() + " " + Padded("[" + std::to_string(getpid()) + "]", kPidWidth) + " " +
                Padded(LevelName(level), kLevelWidth) + " " +
                Padded(ScopeName(scope), kScopeWidth) + " ";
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

    void Logger::Error(const std::string& message) const {
        Write(Scope::kCommand, Level::kError, message);
    }

    void Logger::Note(const std::string& message) const {
        Write(Scope::kCommand, Level::kNote, message);
    }

    void Logger::Warning(const std::string& message) const {
        Write(Scope::kCommand, Level::kWarning, message);
    }

    void Logger::Info(const std::string& message) const {
        Write(Scope::kCommand, Level::kInfo, message);
    }

    void Logger::Debug(const std::string& message) const {
        Write(Scope::kCommand, Level::kDebug, message);
    }

    std::string Logger::ScopeName(Scope scope) const {
        switch (scope) {
            case Scope::kCommand:
                return command_;
            case Scope::kTensorFlow:
                return "TENSORFLOW";
            case Scope::kGrpc:
                return "GRPC";
            case Scope::kFuse:
                return "FUSE";
        }

        return "";
    }

    std::string Logger::LevelName(Level level) {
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

    std::string Logger::Now() {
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

    std::string Logger::Painted(Scope scope, Level level, std::string_view message) const {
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
        const inner::text::Colorizer colorizer(colors_);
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

    std::string Logger::Padded(std::string text, std::size_t width) {
        text.resize(std::max(width, text.size()), ' ');

        return text;
    }

}
