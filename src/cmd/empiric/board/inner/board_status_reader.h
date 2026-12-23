// The statuses of the boards of TensorBoard, read from /proc, each with the
// mount of its graph if it is mounted. A board that is gone is not one
// (boards::List()): each is up.

#pragma once

#include <string>
#include <vector>

#include "boards/boards.h"
#include "cmd/empiric/components/status.h"

namespace empiric {

class BoardStatusReader {
public:
    Status Read(const boards::Board& board) const;

    // The boards on the logdir of the graph `name`, the target of a mount or
    // its source. Throws std::runtime_error when there is none.
    std::vector<Status> Read(const std::string& name) const;

    // All the boards of this machine.
    std::vector<Status> ReadAll() const;
};

} // namespace empiric
