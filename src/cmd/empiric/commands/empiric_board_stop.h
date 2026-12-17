// empiric board stop target|source: stops the boards on the logdir of a
// graph, named as a mount is, and waits for their end. The graph need not
// be mounted, nor be: its logdir is found by its path.

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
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

inline bool Alive(pid_t pid) {
    const std::vector<board::Board> boards = board::List();
    return std::any_of(boards.begin(), boards.end(), [pid](const auto& b) { return b.pid == pid; });
}

} // namespace board_stop

inline void EmpiricBoardStop(CLI::App& board) {
    CLI::App* command = board.add_subcommand(
        "stop",
        "Stops the boards on the logdir of a graph and waits for their end."
    );
    // The values live as long as the command: its callback holds them.
    auto what = std::make_shared<std::string>();
    command->add_option("graph", *what, "the target of a mount, or its source: a graph")
        ->type_name("<target|source>")
        ->required();
    command->callback([what] {
        const std::string logdir = board::LogdirOf(*what);
        std::vector<board::Board> chosen;
        for (const board::Board& one : board::List()) {
            if (one.logdir == logdir) {
                chosen.push_back(one);
            }
        }
        if (chosen.empty()) {
            throw std::runtime_error(logdir + ": no board shows it");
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
