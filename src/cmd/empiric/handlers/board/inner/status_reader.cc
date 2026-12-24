#include "cmd/empiric/handlers/board/inner/status_reader.h"

#include <stdexcept>
#include <string>
#include <vector>

#include "inner/mounts/mount.h"

namespace empiric::cmd::empiric::handlers::board {

    inner::process::Status StatusReader::Read(const Board& board) const {
        const std::string graph = board.logdir.empty() ? "" : graphs_.OfLogdir(board.logdir);
        std::string mount;
        for (const ::empiric::inner::mounts::Mount& one : mounts_.List()) {
            if (!graph.empty() && one.graph == graph) {
                mount = one.dir;
            }
        }

        return {
            .kind = inner::process::Status::Kind::kBoard,
            .values = {
                "up",
                std::to_string(board.pid),
                board.Listen(),
                Or(graph),
                Or(mount),
                Or(board.logdir),
                Or(processes_.Stderr(board.pid)),
                Or(board.samples),
                Or(board.purge),
                Or(board.reload),
                Or(board.title)
            },
        };
    }

    std::vector<inner::process::Status> StatusReader::Read(const std::string& name) const {
        const std::string logdir = graphs_.Logdir(name);
        std::vector<inner::process::Status> statuses;
        for (const Board& one : registry_.List()) {
            if (one.logdir == logdir) {
                statuses.push_back(Read(one));
            }
        }
        if (statuses.empty()) {
            throw std::runtime_error(graphs_.NoBoard(name));
        }

        return statuses;
    }

    std::vector<inner::process::Status> StatusReader::ReadAll() const {
        std::vector<inner::process::Status> all;
        for (const Board& one : registry_.List()) {
            all.push_back(Read(one));
        }

        return all;
    }

    std::string StatusReader::Or(const std::string& value) {
        return value.empty() ? "-" : value;
    }

}
