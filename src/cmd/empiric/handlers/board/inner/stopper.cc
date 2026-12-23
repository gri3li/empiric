#include "cmd/empiric/handlers/board/inner/stopper.h"

#include <algorithm>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <stdexcept>
#include <string>
#include <thread>
#include <vector>

#include "boards/boards.h"

namespace empiric::cmd::empiric::handlers::board {

void Stopper::Stop(const std::string& name) const {
    const std::string logdir = boards::LogdirOf(name);
    std::vector<boards::Board> chosen;
    for (const boards::Board& one : boards::List()) {
        if (one.logdir == logdir) {
            chosen.push_back(one);
        }
    }
    if (chosen.empty()) {
        throw std::runtime_error(boards::NoBoard(name));
    }
    for (const boards::Board& one : chosen) {
        if (kill(one.pid, SIGTERM) != 0) {
            throw std::runtime_error(
                "tensorboard " + std::to_string(one.pid) + ": " + std::strerror(errno)
            );
        }
    }
    const auto end = std::chrono::steady_clock::now() + kWait;
    for (const boards::Board& one : chosen) {
        const auto alive = [&one] {
            const std::vector<boards::Board> all = boards::List();
            return std::any_of(all.begin(), all.end(), [&one](const auto& b) {
                return b.pid == one.pid;
            });
        };
        while (alive()) {
            if (std::chrono::steady_clock::now() > end) {
                throw std::runtime_error(
                    "tensorboard " + std::to_string(one.pid) + " did not end in " +
                    std::to_string(kWait.count()) + " s"
                );
            }
            std::this_thread::sleep_for(std::chrono::milliseconds(50));
        }
        const std::string number = std::to_string(one.pid);
        std::printf(
            "tensorboard %s stopped\n",
            colorizer_.Colorize(::empiric::inner::text::Colorizer::Role::kValue, number).c_str()
        );
    }
}

} // namespace empiric::cmd::empiric::handlers::board
