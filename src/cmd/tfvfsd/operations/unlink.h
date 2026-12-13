// The operation unlink of FUSE: removes a node.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_UNLINK_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_UNLINK_H_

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
    return Change("rm", path, [&] { GetMount().model.Remove(location->name); });
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_UNLINK_H_
