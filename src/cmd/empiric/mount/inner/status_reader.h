// The statuses of the mounts of empiricd, read from /proc and the files of
// each mount. A mount whose empiricd is gone is dead, with no process, nor
// server, and a note on stderr says how to unmount it.

#pragma once

#include <string>
#include <vector>

#include "components/process_status.h"
#include "mounts/mounts.h"

namespace empiric::cmd::empiric::mount {

class StatusReader {
public:
    ProcessStatus Read(const mounts::Mount& mount) const;

    // The status of the mount that `name` names, its target or its source.
    // Throws std::runtime_error when there is none.
    ProcessStatus Read(const std::string& name) const;

    // All the mounts of this machine.
    std::vector<ProcessStatus> ReadAll() const;

private:
    static std::string Or(const std::string& value);
};

} // namespace empiric::cmd::empiric::mount
