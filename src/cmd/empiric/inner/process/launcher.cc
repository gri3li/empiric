#include "cmd/empiric/inner/process/launcher.h"

#include <cerrno>
#include <cstring>
#include <fcntl.h>
#include <iostream>
#include <stdexcept>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>

#include "spawn/spawn.h"

namespace empiric::cmd::empiric::inner::process {

pid_t Launcher::Launch(const Program& program, const std::function<bool()>& ready) const {
    const std::string log = program.log.string();
    const int fd = open(log.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
    if (fd < 0) {
        throw std::runtime_error(log + ": " + std::strerror(errno));
    }
    // What it writes is after here.
    const off_t offset = lseek(fd, 0, SEEK_END);
    pid_t pid = 0;
    try {
        pid = spawn::Spawn(program.argv, fd);
    } catch (...) {
        close(fd);
        throw;
    }
    close(fd);

    const auto start = std::chrono::steady_clock::now();
    while (!ready()) {
        int status = 0;
        if (waitpid(pid, &status, WNOHANG) == pid) {
            std::cerr << spawn::Tail(program.log, offset, pid);
            throw std::runtime_error(
                program.name + " did not start, exit code " +
                std::to_string(WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status)) +
                "; log " + log
            );
        }
        if (program.wait && std::chrono::steady_clock::now() > start + *program.wait) {
            throw std::runtime_error(
                program.name + " " + std::to_string(pid) + " did not answer in " +
                std::to_string(program.wait->count()) + " s; log " + log
            );
        }
        std::this_thread::sleep_for(std::chrono::milliseconds(50));
    }
    return pid;
}

} // namespace empiric::cmd::empiric::inner::process
