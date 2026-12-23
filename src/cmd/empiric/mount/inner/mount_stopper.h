// A mount brought down, as empiric mount down does: its empiricd stopped and
// waited for, or, when that died, the directory unmounted; each told of,
// "empiricd 42 stopped", "unmounted /mnt/g".

#pragma once

#include <string>

#include "components/text_colorizer.h"

namespace empiric {

class MountStopper {
public:
    // `colorizer` must outlive the stopper.
    explicit MountStopper(const TextColorizer& colorizer)
        : colorizer_(colorizer) {}

    // Stops the mount that `name` names, its target or its source, and prints
    // what was done to stdout. A busy one is stopped only when `lazy`, as
    // umount --lazy does. Throws std::runtime_error when there is none, it is
    // busy, empiricd does not end in time, or it cannot be unmounted.
    void Stop(const std::string& name, bool lazy) const;

private:
    const TextColorizer& colorizer_;
};

} // namespace empiric
