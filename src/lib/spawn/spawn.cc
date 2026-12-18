#include "spawn/spawn.h"

#include <csignal>
#include <cstring>
#include <fcntl.h>
#include <fstream>
#include <spawn.h>
#include <stdexcept>
#include <system_error>

#include "mounts/mounts.h"

extern char** environ;

namespace empiric::spawn {

namespace fs = std::filesystem;

fs::path LogFile(const std::string& log, const std::string& graph, const std::string& name) {
    const fs::path file =
        log.empty() ? fs::path(mounts::Logs(graph)) / (name + ".log") : fs::absolute(log);
    std::error_code error;
    fs::create_directories(file.parent_path(), error);
    if (error) {
        throw std::runtime_error(
            file.parent_path().string() + ": " + error.message() +
            (log.empty() ? "\nhint: --log-file <file> names another place" : "")
        );
    }
    return file;
}

pid_t Spawn(const std::vector<std::string>& argv, int log) {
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

std::string Tail(const fs::path& log, std::streamoff offset, pid_t pid) {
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

} // namespace empiric::spawn
