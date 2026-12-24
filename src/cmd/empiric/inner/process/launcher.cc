#include "cmd/empiric/inner/process/launcher.h"

#include <cerrno>
#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <spawn.h>
#include <stdexcept>
#include <sys/wait.h>
#include <system_error>
#include <thread>
#include <unistd.h>

#include "inner/mounts/mount.h"

extern char** environ;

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
            pid = Spawn(program.argv, fd);
        } catch (...) {
            close(fd);
            throw;
        }
        close(fd);

        const auto start = std::chrono::steady_clock::now();
        while (!ready()) {
            int status = 0;
            if (waitpid(pid, &status, WNOHANG) == pid) {
                std::cerr << Tail(program.log, offset, pid);
                throw std::runtime_error(
                    program.name + " did not start, exit code " +
                    std::to_string(
                        WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status)
                    ) +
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

    std::filesystem::path Launcher::LogFile(
        const std::string& log,
        const std::string& graph,
        const std::string& name
    ) const {
        const std::filesystem::path file = log.empty()
            ? std::filesystem::path(::empiric::inner::mounts::Mount::Logs(graph)) / (name + ".log")
            : std::filesystem::absolute(log);
        std::error_code error;
        std::filesystem::create_directories(file.parent_path(), error);
        if (error) {
            throw std::runtime_error(
                file.parent_path().string() + ": " + error.message() +
                (log.empty() ? "\nhint: --log-file <file> names another place" : "")
            );
        }

        return file;
    }

    pid_t Launcher::Spawn(const std::vector<std::string>& argv, int log) {
        posix_spawn_file_actions_t actions;
        posix_spawn_file_actions_init(&actions);
        posix_spawn_file_actions_addopen(&actions, 0, "/dev/null", O_RDONLY, 0);
        posix_spawn_file_actions_adddup2(&actions, log, 1);
        posix_spawn_file_actions_adddup2(&actions, log, 2);
        posix_spawnattr_t attributes;
        posix_spawnattr_init(&attributes);
        sigset_t none;
        sigemptyset(&none);
        posix_spawnattr_setsigmask(&attributes, &none);
        posix_spawnattr_setflags(&attributes, POSIX_SPAWN_SETSID | POSIX_SPAWN_SETSIGMASK);
        std::vector<char*> args;
        args.reserve(argv.size() + 1);
        for (const std::string& arg : argv) {
            args.push_back(const_cast<char*>(arg.c_str()));
        }
        args.push_back(nullptr);
        pid_t pid = 0;
        const int error =
            posix_spawn(&pid, argv[0].c_str(), &actions, &attributes, args.data(), environ);
        posix_spawnattr_destroy(&attributes);
        posix_spawn_file_actions_destroy(&actions);
        if (error != 0) {
            throw std::runtime_error(argv[0] + ": " + std::strerror(error));
        }

        return pid;
    }

    std::string Launcher::Tail(const std::filesystem::path& log, std::streamoff offset, pid_t pid) {
        std::ifstream in(log);
        in.seekg(offset);
        const std::string tag = "[" + std::to_string(pid) + "]";
        std::string all, ours, line;
        bool mine = false;
        while (std::getline(in, line)) {
            all += line + "\n";
            // A line of a message starts with its time; the next lines of it,
            // with spaces.
            if (!line.starts_with(' ')) {
                mine = line.find(tag) != std::string::npos;
            }
            if (mine) {
                ours += line + "\n";
            }
        }

        return ours.empty() ? all : ours;
    }

}
