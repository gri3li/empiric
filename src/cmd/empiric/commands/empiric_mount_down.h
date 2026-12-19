// empiric mount down [--lazy] target|source: stops the empiricd of a mount,
// which unmounts and exits, and waits for its end: then the graph is saved
// and its port free. A mount whose empiricd died ("Transport endpoint is not
// connected") is unmounted with fusermount3 -u.
//
// As umount(8), a busy mount is not stopped: a process has its current
// directory in it, or a file of it open. The error lists them. --lazy stops
// it all the same, as umount --lazy: the mount leaves the tree at once, and
// those processes keep what they had, a directory of no mount.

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
#include <vector>

#include "mounts/mounts.h"
#include "style/style.h"

extern char** environ;

namespace empiric {

// What only empiric mount down uses.
namespace down {

// How long empiricd has to end after SIGTERM.
constexpr std::chrono::seconds kWait{10};

// The error of a busy mount: who holds it, and how to free it.
inline std::string Busy(const std::string& dir, const std::vector<mounts::Holder>& holders) {
    std::string text = dir + " is busy:";
    for (const mounts::Holder& holder : holders) {
        text += "\n  " + holder.name + " " + std::to_string(holder.pid) + ": " + holder.what;
    }
    return text + "\nhint: cd to a directory outside " + dir +
        " and close the files there, or empiric mount down --lazy " + dir;
}

// Unmounts `dir` with fusermount3 -u, as a user may, not only root; with -z
// if `lazy`.
inline void Unmount(const std::string& dir, bool lazy) {
    std::vector<const char*> argv = {"fusermount3", "-u"};
    if (lazy) {
        argv.push_back("-z");
    }
    argv.push_back(dir.c_str());
    argv.push_back(nullptr);
    pid_t pid = 0;
    const int error =
        posix_spawnp(&pid, argv[0], nullptr, nullptr, const_cast<char**>(argv.data()), environ);
    if (error != 0) {
        throw std::runtime_error(std::string("fusermount3: ") + std::strerror(error));
    }
    int status = 0;
    waitpid(pid, &status, 0);
    if (!WIFEXITED(status) || WEXITSTATUS(status) != 0) {
        throw std::runtime_error(dir + ": fusermount3 -u did not unmount it");
    }
}

} // namespace down

inline CLI::App* EmpiricMountDown(CLI::App& mount) {
    CLI::App* command =
        mount.add_subcommand("down", "Stop the empiricd of a mount and wait for its end");
    // The values live as long as the command: its callback holds them.
    auto dir = std::make_shared<std::string>();
    auto lazy = std::make_shared<bool>(false);
    command->add_option("mount", *dir, "The target of the mount, or its source: the graph")
        ->type_name("<target|source>")
        ->required();
    // No -l, as of umount: -l is --listen of empiric mount up.
    command
        ->add_flag("--lazy", *lazy, "Stop it even if busy: its users keep a directory of no mount");
    command->callback([dir, lazy] {
        const std::optional<mounts::Mount> mount = mounts::Resolve(*dir);
        if (!mount) {
            throw std::runtime_error(mounts::Path(*dir) + ": no mount of empiricd");
        }
        const std::string target = mount->dir;
        if (!*lazy) {
            if (const std::vector<mounts::Holder> holders = mounts::Holders(target);
                !holders.empty()) {
                throw std::runtime_error(down::Busy(target, holders));
            }
        }
        const std::optional<pid_t> pid = mounts::Daemon(target);
        if (pid) {
            // SIGTERM: empiricd unmounts, then exits.
            if (kill(*pid, SIGTERM) != 0) {
                throw std::runtime_error(
                    "empiricd " + std::to_string(*pid) + ": " + std::strerror(errno)
                );
            }
            const auto end = std::chrono::steady_clock::now() + down::kWait;
            while (mounts::Daemon(target) == pid) {
                if (std::chrono::steady_clock::now() > end) {
                    throw std::runtime_error(
                        "empiricd " + std::to_string(*pid) + " did not end in " +
                        std::to_string(down::kWait.count()) + " s"
                    );
                }
                std::this_thread::sleep_for(std::chrono::milliseconds(50));
            }
            const std::string number = std::to_string(*pid);
            std::printf(
                "empiricd %s stopped\n",
                style::Paint(style::Stream::kOut, style::Role::kValue, number).c_str()
            );
        }
        if (mounts::Find(target)) {
            down::Unmount(target, *lazy);
            std::printf(
                "unmounted %s\n",
                style::Paint(style::Stream::kOut, style::Role::kValue, target).c_str()
            );
        }
    });
    return command;
}

} // namespace empiric
