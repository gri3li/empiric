// The operation create of FUSE: a new node, committed when it is closed.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_CREATE_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_CREATE_H_

#include <sys/stat.h>

#include <cerrno>
#include <cstdint>
#include <optional>

#include "../mount.h"

namespace tfvfs {

// Only a node of the graph is made: a .pbtxt in nodes/. Any other file is
// refused, as the graph has no place for it.
inline int Create(const char* path, mode_t, fuse_file_info* info) {
    const std::optional<layout::Location> location = layout::Parse(path);
    if (location && InFunctions(*location)) {
        return -EROFS;
    }
    if (!location || location->kind != layout::Kind::kNode) {
        return -EPERM;
    }
    Handle* handle = new Handle;
    handle->path = path;
    handle->location = *location;
    handle->dirty = true;
    GetMount().Creating(path, handle);
    info->fh = reinterpret_cast<uint64_t>(handle);
    return 0;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_CREATE_H_
