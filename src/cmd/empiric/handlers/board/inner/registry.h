// The boards of this machine, as /proc shows them. Linux only.

#pragma once

#include <filesystem>
#include <optional>
#include <string>
#include <sys/types.h>
#include <vector>

#include "cmd/empiric/handlers/board/inner/board.h"

namespace empiric::cmd::empiric::handlers::board {

    class Registry {
      public:
        // By pid: the processes of tensorboard, by their --logdir, --port, --host
        // and --bind_all, and --samples_per_plugin, --purge_orphaned_data,
        // --reload_interval and --window_title. A zombie is not one.
        std::vector<Board> List() const;

      private:
        // The arguments of a process, from /proc/<pid>/cmdline; none if it is gone.
        static std::optional<std::vector<std::string>> Arguments(pid_t pid);
        // Whether `pid` is a zombie: it ended, and nothing has waited for it.
        static bool Zombie(pid_t pid);
        // The working directory of `pid`, for a relative --logdir.
        static std::filesystem::path WorkingDirectory(pid_t pid);
        // The board of a process, if it is tensorboard: its program, or its first
        // argument after python, is named so.
        static std::optional<Board> BoardOf(pid_t pid);
    };

}
