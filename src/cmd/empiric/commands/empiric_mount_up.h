// empiric mount up [--listen <host:port>] [--log-file <file>]
// [--log-level <level>] [--mkdir] source target: starts empiricd in the background, in a session of its own, with its
// output in a log, and returns once the graph is mounted. If empiricd exits
// first, it prints what empiricd wrote and exits 1. As docker compose up, it
// is up once: the same graph at the same target, mounted already, is left as
// it is, whatever the options, and printed as by a start, with a note on
// stderr.
//
// The options of empiricd are declared here again, not shared: one line each.
// test/cli-mount-up-options.test.sh checks that every option of empiricd
// is here, with its default. --verbose of empiricd is --log-level here, by
// name, as --verbose here is of empiric itself.
//
// empiricd is the one next to empiric: make install puts them together, and
// in a build both are in build/bin/. So an empiricd of PATH never runs with
// an empiric of another version.

#pragma once

#include <CLI/CLI.hpp>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <memory>
#include <optional>
#include <signal.h>
#include <spawn.h>
#include <stdexcept>
#include <string>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include "client/client.h"
#include "endpoint/endpoint.h"
#include "mounts/mounts.h"

extern char** environ;

namespace empiric {

// What only empiric mount up uses.
namespace up {

namespace fs = std::filesystem;

// The log when --log-file does not name one: in the logs of the graph,
// <graph>.logs/ next to it, as its logdir; every empiricd of the graph
// appends to it, its lines told apart by their pid (log/log.h).
inline const char kLog[] = "<graph>.logs/empiricd.log";

// The level of --log-level by default, of empiric mount up and board up:
// what goes wrong, as the terminal tells the rest.
inline const char kLevel[] = "warning";

// The log of a program, `name`, for `graph`, the source of its mount: `log`
// if it names one, else <graph>.logs/<name>.log. Its directory is created;
// an error of it has --log-file in its hint, as for a graph in a directory
// only for reading.
inline fs::path LogFile(const std::string& log, const std::string& graph, const std::string& name) {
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

// The levels of --log-level, as the levels of -v of empiricd: none, -v, -vv,
// -vvv.
inline const std::vector<std::string> kLevels = {"error", "warning", "info", "debug"};

// The -v of empiricd for a level of kLevels: "" for error.
inline std::string Verbose(const std::string& level) {
    for (size_t i = 1; i < kLevels.size(); ++i) {
        if (kLevels[i] == level) {
            return "-" + std::string(i, 'v');
        }
    }
    return "";
}

// The empiricd next to this empiric.
inline fs::path Daemon() {
    const fs::path daemon = fs::read_symlink("/proc/self/exe").parent_path() / "empiricd";
    if (!fs::exists(daemon)) {
        throw std::runtime_error(daemon.string() + ": no empiricd next to empiric");
    }
    return daemon;
}

// What the empiricd `pid` wrote to `log` from `offset` on: its lines, by the
// pid that starts them, and the lines under them. All the text from
// `offset` if none has the pid, as a message that did not come through the
// log of empiricd.
inline std::string Tail(const fs::path& log, std::streamoff offset, pid_t pid) {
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

// Starts `argv` in a session of its own, so the end of this terminal does
// not stop it, with stdin from /dev/null and stdout and stderr to `log`, its
// end. The signals are as by default, whatever the mask of this process.
inline pid_t Spawn(const std::vector<std::string>& argv, int log) {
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

} // namespace up

inline void EmpiricMountUp(CLI::App& mount) {
    CLI::App* command = mount.add_subcommand(
        "up",
        "Starts empiricd in the background with a graph at a directory."
    );
    // The values live as long as the command: its callback holds them.
    auto graph = std::make_shared<std::string>();
    auto dir = std::make_shared<std::string>();
    auto listen = std::make_shared<std::string>("127.0.0.1:1561");
    auto log = std::make_shared<std::string>();
    auto level = std::make_shared<std::string>(up::kLevel);
    auto mkdir = std::make_shared<bool>(false);
    // As those of empiricd: source and target, as in mount(8).
    command->add_option("source", *graph, "the graph to mount: a .pbtxt or .pb file")
        ->type_name("<path>")
        ->required();
    command->add_option("target", *dir, "where to mount it")->type_name("<dir>")->required();
    // As --listen of empiricd, which checks it.
    command
        ->add_option(
            "-l,--listen",
            *listen,
            "where to listen: <host:port>, <host> or :<port>; 0.0.0.0 for all"
        )
        ->type_name("<host:port>")
        ->capture_default_str();
    command->add_option("-f,--log-file", *log, "where empiricd writes, appended")
        ->type_name("<file>")
        ->default_str(up::kLog);
    // warning, not the error of empiricd: what goes wrong, as the terminal
    // tells the rest, such as where it is mounted.
    command
        ->add_option(
            "-e,--log-level",
            *level,
            "what empiricd writes: error, warning, info or debug"
        )
        ->type_name("<level>")
        // The levels are in the description: not again after <level>.
        ->check(CLI::IsMember(up::kLevels).description(""))
        ->capture_default_str();
    // As mount --mkdir of util-linux: only when asked, so that a typo in the
    // target is an error, not a new directory.
    command->add_flag("-m,--mkdir", *mkdir, "create the target directory if it is missing");
    command->callback([graph, dir, listen, log, level, mkdir] {
        namespace fs = std::filesystem;
        std::string target = mounts::Path(*dir);
        const std::string source = mounts::Path(*graph);
        if (const std::optional<mounts::Mount> there = mounts::Find(target)) {
            // Up already: as it is, whatever the options, as docker compose
            // up. A note on stderr, the line of a start on stdout.
            const std::optional<pid_t> pid = mounts::Daemon(target);
            if (there->graph == source && pid) {
                std::fprintf(
                    stderr,
                    "empiricd mounts %s at %s already\n",
                    source.c_str(),
                    target.c_str()
                );
                std::printf(
                    "empiricd %d: %s at %s, %s, log %s\n",
                    static_cast<int>(*pid),
                    source.c_str(),
                    target.c_str(),
                    client::Server(target).c_str(),
                    mounts::Stderr(*pid).c_str()
                );
                return;
            }
            throw std::runtime_error(
                target + ": empiricd mounts " + there->graph + " there already" +
                (pid ? "" : ", and is gone: empiric mount down " + target + " unmounts it")
            );
        }
        // Here, as empiricd checks it by a lock, so that its error is not in
        // the log only.
        for (const mounts::Mount& mount : mounts::List()) {
            if (mount.graph == source) {
                throw std::runtime_error(mounts::MountedAlready(mount));
            }
        }
        // Here, as empiricd checks it, so that its error is not in the log only.
        endpoint::Endpoint address;
        try {
            address = endpoint::Parse(*listen, {.host = "127.0.0.1", .port = 1561});
        } catch (const std::invalid_argument& error) {
            throw CLI::ValidationError("--listen", error.what());
        }
        if (!endpoint::Free(address)) {
            throw std::runtime_error(endpoint::InUse(address));
        }
        // Here, before empiricd starts: its error would come through the log.
        std::error_code error;
        if (!fs::is_directory(target, error)) {
            if (fs::exists(target, error)) {
                throw std::runtime_error(target + ": not a directory");
            }
            if (!*mkdir) {
                throw std::runtime_error(target + ": no such directory; --mkdir creates it");
            }
            fs::create_directories(target);
            // Its parents may be symbolic links: the path as the kernel has it.
            target = mounts::Path(*dir);
        }
        const fs::path file = up::LogFile(*log, source, "empiricd");
        const int fd = open(file.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
        if (fd < 0) {
            throw std::runtime_error(file.string() + ": " + std::strerror(errno));
        }
        const off_t offset = lseek(fd, 0, SEEK_END);
        std::vector<std::string> argv = {
            up::Daemon().string(),
            source,
            target,
            "--listen",
            endpoint::Text(address),
        };
        if (const std::string verbose = up::Verbose(*level); !verbose.empty()) {
            argv.push_back(verbose);
        }
        pid_t pid = 0;
        try {
            pid = up::Spawn(argv, fd);
        } catch (...) {
            close(fd);
            throw;
        }
        close(fd);

        // Until the graph is mounted, or empiricd exits first. Nothing waits
        // for it after: it lives on, in its own session.
        while (!mounts::Find(target)) {
            int status = 0;
            if (waitpid(pid, &status, WNOHANG) == pid) {
                std::cerr << up::Tail(file, offset, pid);
                throw std::runtime_error(
                    "empiricd did not start, exit code " +
                    std::to_string(
                        WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status)
                    ) +
                    "; log " + file.string()
                );
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        std::printf(
            "empiricd %d: %s at %s, %s, log %s\n",
            static_cast<int>(pid),
            argv[1].c_str(),
            target.c_str(),
            client::Server(target).c_str(),
            file.c_str()
        );
    });
}

} // namespace empiric
