// empiric board: the processes of TensorBoard on this machine: start one on
// the logdir of a graph, stop one, see them. A board is named as a mount is,
// by the target or the source: its logdir is that of the graph,
// <graph>.events next to it, so a graph names it after the unmount too. Without a command, it prints its
// help.
//
// A board is a process of its own, apart from the mounts: it outlives a
// mount, and one may show many logdirs. What a board is comes from /proc, as
// what a mount is: the processes of tensorboard and their --logdir, --port
// and --host. No pid file, nothing of its own; so a TensorBoard started by
// hand is one too.

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <string>
#include <sys/types.h>
#include <vector>

#include "mounts/mounts.h"

namespace empiric {

// What the commands of empiric board share.
namespace board {

namespace fs = std::filesystem;

// The port of TensorBoard when it is not told one.
constexpr int kPort = 6006;

// A process of TensorBoard.
struct Board {
    pid_t pid;
    std::string logdir; // as it was given, made absolute; "" for none
    int port;
    std::string host; // "" when not given: TensorBoard takes localhost
};

// The arguments of a process, from /proc/<pid>/cmdline; none if it is gone.
inline std::optional<std::vector<std::string>> Arguments(pid_t pid) {
    std::ifstream in("/proc/" + std::to_string(pid) + "/cmdline", std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    const std::string text{std::istreambuf_iterator<char>(in), {}};
    std::vector<std::string> args;
    size_t start = 0;
    while (start < text.size()) {
        const size_t end = text.find('\0', start);
        args.push_back(text.substr(start, end - start));
        start = end == std::string::npos ? text.size() : end + 1;
    }
    return args;
}

// Whether `pid` is a zombie: it ended, and nothing has waited for it.
inline bool Zombie(pid_t pid) {
    std::ifstream in("/proc/" + std::to_string(pid) + "/stat");
    std::string text;
    std::getline(in, text);
    const size_t paren = text.rfind(')');
    return paren == std::string::npos || paren + 2 >= text.size() || text[paren + 2] == 'Z';
}

// The working directory of `pid`, for a relative --logdir.
inline fs::path WorkingDirectory(pid_t pid) {
    std::error_code error;
    return fs::read_symlink("/proc/" + std::to_string(pid) + "/cwd", error);
}

// The board of a process, if it is tensorboard: its program, or its first
// argument after python, is named so.
inline std::optional<Board> BoardOf(pid_t pid) {
    const std::optional<std::vector<std::string>> args = Arguments(pid);
    if (!args || args->empty() || Zombie(pid)) {
        return std::nullopt;
    }
    size_t first = 0;
    while (first < args->size() && first < 2 &&
           fs::path((*args)[first]).filename() != "tensorboard") {
        ++first;
    }
    if (first == args->size() || first == 2) {
        return std::nullopt;
    }
    Board board{.pid = pid, .logdir = "", .port = kPort, .host = ""};
    // --name value or --name=value.
    const auto value = [&](size_t& i, const std::string& name) -> std::optional<std::string> {
        const std::string& arg = (*args)[i];
        if (arg == name && i + 1 < args->size()) {
            return (*args)[++i];
        }
        if (arg.starts_with(name + "=")) {
            return arg.substr(name.size() + 1);
        }
        return std::nullopt;
    };
    for (size_t i = first + 1; i < args->size(); ++i) {
        if (const auto logdir = value(i, "--logdir")) {
            fs::path path(*logdir);
            if (path.is_relative()) {
                path = WorkingDirectory(pid) / path;
            }
            path = path.lexically_normal();
            board.logdir = (path.has_filename() ? path : path.parent_path()).string();
        } else if (const auto port = value(i, "--port")) {
            board.port = std::atoi(port->c_str());
        } else if (const auto host = value(i, "--host")) {
            board.host = *host;
        } else if ((*args)[i] == "--bind_all") {
            board.host = "0.0.0.0";
        }
    }
    return board;
}

// The boards of this machine, by pid.
inline std::vector<Board> List() {
    std::vector<Board> boards;
    std::error_code error;
    for (const fs::directory_entry& entry : fs::directory_iterator("/proc", error)) {
        const std::string name = entry.path().filename();
        if (name.empty() || !std::all_of(name.begin(), name.end(), ::isdigit)) {
            continue;
        }
        if (const std::optional<Board> board = BoardOf(std::atoi(name.c_str()))) {
            boards.push_back(*board);
        }
    }
    std::sort(boards.begin(), boards.end(), [](const Board& a, const Board& b) {
        return a.pid < b.pid;
    });
    return boards;
}

// Where a browser opens a board: localhost when it listens at all the
// interfaces or at the loopback.
inline std::string Url(const Board& board) {
    std::string host = board.host.empty() || board.host == "0.0.0.0" || board.host == "127.0.0.1" ||
            board.host == "::"
        ? "localhost"
        : board.host;
    if (host.find(':') != std::string::npos) {
        host = "[" + host + "]";
    }
    return "http://" + host + ":" + std::to_string(board.port);
}

// The graph that `name` names: a mount, by its target or its source, or a
// graph file, mounted or not, as mounts::Path() gives it. A directory that
// is no mount is an error: it has no graph.
inline std::string GraphOf(const std::string& name) {
    if (const std::optional<mounts::Mount> mount = mounts::Resolve(name)) {
        return mount->graph;
    }
    std::error_code error;
    if (fs::is_directory(name, error)) {
        throw std::runtime_error(
            mounts::Path(name) +
            ": no mount of empiricd; name its graph, as the logdir is next to it"
        );
    }
    return mounts::Path(name);
}

// The logdir of the graph that `name` names, as GraphOf() finds it:
// <graph>.events next to it (mounts::Logdir).
inline std::string LogdirOf(const std::string& name) {
    return mounts::Logdir(GraphOf(name));
}

} // namespace board

// The group: main() adds its commands to what it returns.
inline CLI::App& EmpiricBoard(CLI::App& empiric) {
    CLI::App* group = empiric.add_subcommand(
        "board",
        "the processes of TensorBoard on this machine: start one on the logdir of a graph"
    );
    group->callback([group] {
        if (group->get_subcommands().empty()) {
            std::cout << group->help();
        }
    });
    return *group;
}

} // namespace empiric
