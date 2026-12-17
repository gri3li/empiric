// empiric board start [--port <port>] [--host <host>] <dir>: starts
// TensorBoard in the background on a logdir, in a session of its own, with its
// output in a log, and returns once it answers. It prints its address alone,
// for a pipe: `xdg-open "$(empiric board start /mnt/g)"`.
//
//   http://localhost:6006
//
// <dir> is the root of a mount, whose logdir is in .empiric/logdir, or a
// logdir itself. A board on that logdir already is not started again: its
// address is printed, and a note on stderr.
// The port is the first free from 6006 unless --port. If TensorBoard exits
// first, it prints what TensorBoard wrote and exits 1.

#pragma once

#include <CLI/CLI.hpp>
#include <arpa/inet.h>
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <iostream>
#include <memory>
#include <netdb.h>
#include <netinet/in.h>
#include <stdexcept>
#include <string>
#include <sys/socket.h>
#include <sys/wait.h>
#include <thread>
#include <unistd.h>
#include <vector>

#include "empiric_board.h"
#include "empiric_mount_start.h"

namespace empiric {

// What only empiric board start uses.
namespace board_start {

namespace fs = std::filesystem;

// The log of every TensorBoard that empiric starts, next to that of empiricd.
inline const char kLog[] = "~/.local/state/empiric/tensorboard.log";

// How long TensorBoard has to answer: it loads TensorFlow first.
constexpr std::chrono::seconds kWait{120};

// The ports tried after 6006 for a free one.
constexpr int kPorts = 100;

// tensorboard in PATH.
inline fs::path Program() {
    const char* path = std::getenv("PATH");
    std::string dirs = path == nullptr ? "" : path;
    size_t start = 0;
    while (start <= dirs.size()) {
        const size_t end = std::min(dirs.find(':', start), dirs.size());
        const fs::path program = fs::path(dirs.substr(start, end - start)) / "tensorboard";
        if (access(program.c_str(), X_OK) == 0) {
            return program;
        }
        start = end + 1;
    }
    throw std::runtime_error("no tensorboard in PATH; pip install tensorboard");
}

// Whether a socket connects to `host`:`port`, or binds there when `bind`.
inline bool Try(const std::string& host, int port, bool bind) {
    addrinfo hints{};
    hints.ai_family = AF_UNSPEC;
    hints.ai_socktype = SOCK_STREAM;
    hints.ai_flags = bind ? AI_PASSIVE : 0;
    addrinfo* found = nullptr;
    const std::string service = std::to_string(port);
    if (getaddrinfo(host.c_str(), service.c_str(), &hints, &found) != 0) {
        return false;
    }
    bool done = false;
    for (const addrinfo* address = found; address != nullptr && !done; address = address->ai_next) {
        const int fd = socket(address->ai_family, address->ai_socktype | SOCK_CLOEXEC, 0);
        if (fd < 0) {
            continue;
        }
        done = bind ? ::bind(fd, address->ai_addr, address->ai_addrlen) == 0
                    : connect(fd, address->ai_addr, address->ai_addrlen) == 0;
        close(fd);
    }
    freeaddrinfo(found);
    return done;
}

// The host to bind and to connect to for `host`: localhost for none.
inline std::string Local(const std::string& host) {
    return host.empty() ? "localhost" : host;
}

// Whether `port` is free at `host`: no board has it, nothing answers there,
// and it binds. localhost may be two addresses, ::1 and 127.0.0.1, and a
// board may hold only one of them.
inline bool Free(const std::string& host, int port) {
    const std::vector<board::Board> boards = board::List();
    const bool taken =
        std::any_of(boards.begin(), boards.end(), [port](const auto& b) { return b.port == port; });
    return !taken && !Try(Local(host), port, false) && Try(Local(host), port, true);
}

// The first port from 6006 that is Free() at `host`.
inline int FreePort(const std::string& host) {
    for (int port = board::kPort; port < board::kPort + kPorts; ++port) {
        if (Free(host, port)) {
            return port;
        }
    }
    throw std::runtime_error(
        "no free port from " + std::to_string(board::kPort) + " to " +
        std::to_string(board::kPort + kPorts - 1) + "; name one with --port"
    );
}

} // namespace board_start

inline void EmpiricBoardStart(CLI::App& board) {
    CLI::App* command = board.add_subcommand(
        "start",
        "Starts TensorBoard in the background on the logdir of a mount, or on a logdir, and "
        "prints its address."
    );
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    auto port = std::make_shared<int>(0);
    auto host = std::make_shared<std::string>();
    auto log = std::make_shared<std::string>();
    command
        ->add_option(
            "dir",
            *dir,
            "the root of a mount, whose .empiric/logdir it shows, or a logdir"
        )
        ->type_name("<dir>")
        ->required();
    command->add_option("-p,--port", *port, "where TensorBoard listens")
        ->type_name("<port>")
        ->default_str("the first free from 6006")
        ->check(CLI::Range(1, 65535));
    command
        ->add_option(
            "-H,--host",
            *host,
            "the address TensorBoard listens at; 0.0.0.0 for all, as from out of a container"
        )
        ->type_name("<host>")
        ->default_str("localhost");
    command->add_option("-f,--log-file", *log, "where TensorBoard writes, appended")
        ->type_name("<file>")
        ->default_str(board_start::kLog);
    command->callback([dir, port, host, log] {
        namespace fs = std::filesystem;
        const std::string logdir = board::LogdirOf(*dir);
        for (const board::Board& running : board::List()) {
            if (running.logdir == logdir) {
                std::fprintf(
                    stderr,
                    "tensorboard %d shows %s already\n",
                    static_cast<int>(running.pid),
                    logdir.c_str()
                );
                std::printf("%s\n", board::Url(running).c_str());
                return;
            }
        }
        std::error_code error;
        if (!fs::is_directory(logdir, error)) {
            throw std::runtime_error(logdir + ": no such directory");
        }
        const fs::path program = board_start::Program();
        // A port taken would answer by another process: refused here, as
        // TensorBoard would only exit.
        if (*port != 0 && !board_start::Free(*host, *port)) {
            throw std::runtime_error("the port " + std::to_string(*port) + " is in use");
        }
        const int listen = *port != 0 ? *port : board_start::FreePort(*host);

        const fs::path file = log->empty() ? start::DefaultLog().parent_path() / "tensorboard.log"
                                           : fs::absolute(*log);
        fs::create_directories(file.parent_path());
        const int fd = open(file.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0644);
        if (fd < 0) {
            throw std::runtime_error(file.string() + ": " + std::strerror(errno));
        }
        const off_t offset = lseek(fd, 0, SEEK_END);
        std::vector<std::string> argv =
            {program.string(), "--logdir", logdir, "--port", std::to_string(listen)};
        if (!host->empty()) {
            argv.insert(argv.end(), {"--host", *host});
        }
        pid_t pid = 0;
        try {
            pid = start::Spawn(argv, fd);
        } catch (...) {
            close(fd);
            throw;
        }
        close(fd);

        // Until it answers, or exits first. Nothing waits for it after: it
        // lives on, in its own session.
        const auto end = std::chrono::steady_clock::now() + board_start::kWait;
        while (!board_start::Try(board_start::Local(*host), listen, false)) {
            int status = 0;
            if (waitpid(pid, &status, WNOHANG) == pid) {
                std::cerr << start::Tail(file, offset, pid);
                throw std::runtime_error(
                    "tensorboard did not start, exit code " +
                    std::to_string(
                        WIFEXITED(status) ? WEXITSTATUS(status) : 128 + WTERMSIG(status)
                    ) +
                    "; log " + file.string()
                );
            }
            if (std::chrono::steady_clock::now() > end) {
                throw std::runtime_error(
                    "tensorboard " + std::to_string(pid) + " did not answer in " +
                    std::to_string(board_start::kWait.count()) + " s; log " + file.string()
                );
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        }
        const board::Board started{.pid = pid, .logdir = logdir, .port = listen, .host = *host};
        std::printf("%s\n", board::Url(started).c_str());
    });
}

} // namespace empiric
