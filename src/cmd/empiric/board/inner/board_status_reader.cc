#include "cmd/empiric/board/inner/board_status_reader.h"

#include <stdexcept>
#include <string>
#include <vector>

#include "mounts/mounts.h"

namespace empiric {
namespace {

std::string Or(const std::string& value) {
    return value.empty() ? "-" : value;
}

} // namespace

ProcessStatus BoardStatusReader::Read(const boards::Board& board) const {
    const std::string graph = board.logdir.empty() ? "" : boards::GraphOfLogdir(board.logdir);
    std::string mount;
    for (const mounts::Mount& one : mounts::List()) {
        if (!graph.empty() && one.graph == graph) {
            mount = one.dir;
        }
    }
    return {
        .kind = ProcessStatus::Kind::kBoard,
        .values = {
            "up",
            std::to_string(board.pid),
            boards::Listen(board),
            Or(graph),
            Or(mount),
            Or(board.logdir),
            Or(mounts::Stderr(board.pid)),
            Or(board.samples),
            Or(board.purge),
            Or(board.reload),
            Or(board.title)
        },
    };
}

std::vector<ProcessStatus> BoardStatusReader::Read(const std::string& name) const {
    const std::string logdir = boards::LogdirOf(name);
    std::vector<ProcessStatus> statuses;
    for (const boards::Board& one : boards::List()) {
        if (one.logdir == logdir) {
            statuses.push_back(Read(one));
        }
    }
    if (statuses.empty()) {
        throw std::runtime_error(boards::NoBoard(name));
    }
    return statuses;
}

std::vector<ProcessStatus> BoardStatusReader::ReadAll() const {
    std::vector<ProcessStatus> all;
    for (const boards::Board& one : boards::List()) {
        all.push_back(Read(one));
    }
    return all;
}

} // namespace empiric
