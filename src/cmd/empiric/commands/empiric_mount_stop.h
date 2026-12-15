// empiric mount stop <dir>: stops the empiricd of a mount, which unmounts and
// exits, and waits for its end: then the graph is saved and its port free. A
// mount whose empiricd died ("Transport endpoint is not connected") is
// unmounted with fusermount3 -u.

#pragma once

#include <CLI/CLI.hpp>
#include <cerrno>
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstring>
#include <memory>
#include <optional>
#include <spawn.h>
#include <stdexcept>
#include <string>
#include <sys/wait.h>
#include <thread>

#include "mounts/mounts.h"

extern char** environ;

namespace empiric {

// What only empiric mount stop uses.
namespace stop {

// How long empiricd has to end after SIGTERM.
constexpr std::chrono::seconds kWait{10};

// Unmounts `dir` with fusermount3 -u, as a user may, not only root.
inline void Unmount(const std::string& dir) {
    const char* argv[] = {"fusermount3", "-u", dir.c_str(), nullptr};
    pid_t pid = 0;
    const int error =
        posix_spawnp(&pid, argv[0], nullptr, nullptr, const_cast<char**>(argv), environ);
    if (error != 0) {
        throw std::runtime_error(std::string("fusermount3: ") + std::strerror(error));
    }
    int status = 0;
    waitpid(pid, &status, 0);
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        throw std::runtime_error(dir + ": fusermount3 -u did not unmount it");
    }
}

} // namespace stop

inline void EmpiricMountStop(CLI::App& mount) {
    CLI::App* command = mount.add_subcommand(
        "stop",
        "Stops the empiricd of a mount and waits for its end: the mount is gone, the graph saved, "
        "the port free."
    );
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    command->add_option("dir", *dir, "the directory of the mount")->type_name("<dir>")->required();
    command->callback([dir] {
        const std::string target = mounts::Path(*dir);
        const std::optional<pid_t> pid = mounts::Daemon(target);
        if (!pid && !mounts::Find(target)) {
            throw std::runtime_error(target + ": no mount of empiricd");
        }
        if (pid) {
            // SIGTERM: empiricd unmounts, then exits.
            if (kill(*pid, SIGTERM) != 0) {
                throw std::runtime_error(
                    "empiricd " + std::to_string(*pid) + ": " + std::strerror(errno)
                );
            }
            const auto end = std::chrono::steady_clock::now() + stop::kWait;
            while (mounts::Daemon(target) == pid) {
                if (std::chrono::steady_clock::now() > end) {
                    throw std::runtime_error(
                        "empiricd " + std::to_string(*pid) + " did not end in " +
                        std::to_string(stop::kWait.count()) + " s"
                    );
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            std::printf("empiricd %d stopped\n", static_cast<int>(*pid));
        }
        if (mounts::Find(target)) {
            stop::Unmount(target);
            std::printf("unmounted %s\n", target.c_str());
        }
    });
}

} // namespace empiric
