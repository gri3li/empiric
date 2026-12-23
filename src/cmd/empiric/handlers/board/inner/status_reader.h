// The statuses of the boards of TensorBoard, read from /proc, each with the
// mount of its graph if it is mounted. A board that is gone is not one
// (boards::List()): each is up.

#pragma once

#include <string>
#include <vector>

#include "boards/boards.h"
#include "cmd/empiric/inner/process/status.h"

namespace empiric::cmd::empiric::handlers::board {

class StatusReader {
public:
    inner::process::Status Read(const boards::Board& board) const;

    // The boards on the logdir of the graph `name`, the target of a mount or
    // its source. Throws std::runtime_error when there is none.
    std::vector<inner::process::Status> Read(const std::string& name) const;

    // All the boards of this machine.
    std::vector<inner::process::Status> ReadAll() const;

private:
    static std::string Or(const std::string& value);
};

} // namespace empiric::cmd::empiric::handlers::board
