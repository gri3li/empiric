// A program started in the background, as empiricd and TensorBoard are: in a
// session of its own, its output appended to a log, and waited for until it is
// ready. It lives on after this process: nothing waits for it after.

#pragma once

#include <chrono>
#include <filesystem>
#include <functional>
#include <optional>
#include <string>
#include <sys/types.h>
#include <vector>

namespace empiric::cmd::empiric::inner::process {

class Launcher {
public:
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
};

} // namespace empiric::cmd::empiric::inner::process
