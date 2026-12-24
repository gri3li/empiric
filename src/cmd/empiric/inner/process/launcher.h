// A program started in the background, as empiricd and TensorBoard are: in a
// session of its own, its output appended to a log, and waited for until it is
// ready. It lives on after this process: nothing waits for it after.

#pragma once

#include <chrono>
#include <filesystem>
#include <functional>
#include <ios>
#include <optional>
#include <string>
#include <sys/types.h>
#include <vector>

namespace empiric::cmd::empiric::inner::process {

    class Launcher {
      public:
        // The levels of --log-level, from the least to the most told.
        static inline const std::vector<std::string> kLevels =
            {"error", "warning", "info", "debug"};

        // The level of --log-level by default: what goes wrong, as the terminal
        // tells the rest.
        static constexpr char kLevel[] = "warning";

        // What is started.
        struct Program {
            std::string name; // what errors call it
            std::vector<std::string> argv;
            std::filesystem::path log; // takes its stdout and stderr, appended
            // How long it has to get ready; without it, for as long as it runs.
            std::optional<std::chrono::seconds> wait{};
        };

        // Starts `program` and returns its pid once `ready` is true. Throws
        // std::runtime_error when the log cannot be opened, it cannot be started,
        // it exits first, then with what it wrote on stderr, or it is not ready
        // in `program.wait`.
        pid_t Launch(const Program& program, const std::function<bool()>& ready) const;

        // The log of a program, `name`, for `graph`, the source of its mount: `log`
        // if it names one, else <graph>.logs/<name>.log (Mount::Logs). Its
        // directory is created; an error of it, std::runtime_error, has --log-file
        // in its hint, as for a graph in a directory only for reading.
        std::filesystem::path LogFile(
            const std::string& log,
            const std::string& graph,
            const std::string& name
        ) const;

      private:
        // Starts `argv` in a session of its own, so the end of this terminal does
        // not stop it, with stdin from /dev/null and stdout and stderr to `log`,
        // its end. The signals are as by default, whatever the mask of this
        // process. Throws std::runtime_error.
        static pid_t Spawn(const std::vector<std::string>& argv, int log);

        // What the process `pid` wrote to `log` from `offset` on: its lines, by the
        // pid that starts them, as the log of empiricd has them (inner/log/logger.h), and
        // the lines under them. All the text from `offset` if none has the pid, as
        // a message that did not come through that log, or a program of another
        // log.
        static std::string Tail(const std::filesystem::path& log, std::streamoff offset, pid_t pid);
    };

}
