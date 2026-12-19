// empiric board down target|source: stops the boards on the logdir of a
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

#include "boards/boards.h"
#include "style/style.h"

namespace empiric {

// What only empiric board down uses.
namespace board_down {

// How long TensorBoard has to end after SIGTERM.
constexpr std::chrono::seconds kWait{10};

inline bool Alive(pid_t pid) {
    const std::vector<boards::Board> all = boards::List();
    return std::any_of(all.begin(), all.end(), [pid](const auto& b) { return b.pid == pid; });
}

} // namespace board_down

inline CLI::App* EmpiricBoardDown(CLI::App& board) {
    CLI::App* command = board.add_subcommand(
        "down",
        "Stop the boards on the logdir of a graph and wait for their end"
    );
    // The values live as long as the command: its callback holds them.
    auto what = std::make_shared<std::string>();
    command->add_option("graph", *what, "The target of a mount, or its source: a graph")
        ->type_name("<target|source>")
        ->required();
    command->callback([what] {
        const std::string logdir = boards::LogdirOf(*what);
        std::vector<boards::Board> chosen;
        for (const boards::Board& one : boards::List()) {
            if (one.logdir == logdir) {
                chosen.push_back(one);
            }
        }
        if (chosen.empty()) {
            throw std::runtime_error(boards::NoBoard(*what));
        }
        for (const boards::Board& one : chosen) {
            if (kill(one.pid, SIGTERM) != 0) {
                throw std::runtime_error(
                    "tensorboard " + std::to_string(one.pid) + ": " + std::strerror(errno)
                );
            }
        }
        const auto end = std::chrono::steady_clock::now() + board_down::kWait;
        for (const boards::Board& one : chosen) {
            while (board_down::Alive(one.pid)) {
                if (std::chrono::steady_clock::now() > end) {
                    throw std::runtime_error(
                        "tensorboard " + std::to_string(one.pid) + " did not end in " +
                        std::to_string(board_down::kWait.count()) + " s"
                    );
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            const std::string number = std::to_string(one.pid);
            std::printf(
                "tensorboard %s stopped\n",
                style::Paint(style::Stream::kOut, style::Role::kValue, number).c_str()
            );
        }
    });
    return command;
}

} // namespace empiric
