// The statuses of the mounts of empiricd, read from /proc and the files of
// each mount. A mount whose empiricd is gone is dead, with no process, nor
// server, and a note on stderr says how to unmount it.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/components/status.h"
#include "mounts/mounts.h"

namespace empiric {

class MountStatusReader {
public:
    Status Read(const mounts::Mount& mount) const;

    // The status of the mount that `name` names, its target or its source.
    // Throws std::runtime_error when there is none.
    Status Read(const std::string& name) const;

    // All the mounts of this machine.
    std::vector<Status> ReadAll() const;
};

} // namespace empiric
