// empiric board stop <dir|port>: stops the boards on the logdir of a mount,
// or on a logdir, or the one at a port, and waits for their end.

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "empiric_board.h"

namespace empiric {

// What only empiric board stop uses.
namespace board_stop {

// How long TensorBoard has to end after SIGTERM.
constexpr std::chrono::seconds kWait{10};

inline bool IsPort(const std::string& text) {
    return !text.empty() && std::all_of(text.begin(), text.end(), ::isdigit);
}

inline bool Alive(pid_t pid) {
    const std::vector<board::Board> boards = board::List();
    return std::any_of(boards.begin(), boards.end(), [pid](const auto& b) { return b.pid == pid; });
}

} // namespace board_stop

inline void EmpiricBoardStop(CLI::App& board) {
    CLI::App* command = board.add_subcommand(
        "stop",
        "Stops the boards on the logdir of a mount, or on a logdir, or the one at a port, and "
        "waits for their end."
    );
    // The values live as long as the command: its callback holds them.
    auto what = std::make_shared<std::string>();
    command->add_option("board", *what, "the root of a mount, a logdir, or a port such as 6006")
        ->type_name("<dir|port>")
        ->required();
    command->callback([what] {
        // A directory named as a number is a port: ./6006 names the
        // directory.
        const bool by_port = board_stop::IsPort(*what);
        const std::string logdir = by_port ? "" : board::LogdirOf(*what);
        std::vector<board::Board> chosen;
        for (const board::Board& one : board::List()) {
            if (by_port ? one.port == std::atoi(what->c_str()) : one.logdir == logdir) {
                chosen.push_back(one);
            }
        }
        if (chosen.empty()) {
            throw std::runtime_error(
                by_port ? "no board at the port " + *what : logdir + ": no board shows it"
            );
        }
        for (const board::Board& one : chosen) {
            if (kill(one.pid, SIGTERM) != 0) {
                throw std::runtime_error(
                    "tensorboard " + std::to_string(one.pid) + ": " + std::strerror(errno)
                );
            }
        }
        const auto end = std::chrono::steady_clock::now() + board_stop::kWait;
        for (const board::Board& one : chosen) {
            while (board_stop::Alive(one.pid)) {
                if (std::chrono::steady_clock::now() > end) {
                    throw std::runtime_error(
                        "tensorboard " + std::to_string(one.pid) + " did not end in " +
                        std::to_string(board_stop::kWait.count()) + " s"
                    );
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            std::printf("tensorboard %d stopped\n", static_cast<int>(one.pid));
        }
    });
}

} // namespace empiric
