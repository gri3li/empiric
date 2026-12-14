// The operation unlink of FUSE: removes a node.

#pragma once

#include <cerrno>
#include <optional>

#include "../mount.h"

namespace tfvfs {

// EBUSY for a node that is an input of another.
inline int Unlink(const char* path) {
    const std::optional<layout::Location> location = layout::Parse(path);
    if (location && InFunctions(*location)) {
        return -EROFS;
    }
    if (!location || location->kind != layout::Kind::kNode) {
        return -EPERM;
    }
    return Change("rm", path, [&] { GetMount().schema.Remove(location->name); });
}

} // namespace tfvfs
