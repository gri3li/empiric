// The operation open of FUSE: for writing, a handle with the text of the file.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_OPEN_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_OPEN_H_

#include <fcntl.h>

#include <cerrno>
#include <cstdint>
#include <optional>

#include "../mount.h"

namespace tfvfs {

inline int Open(const char* path, fuse_file_info* info) {
    const std::optional<tree::Entry> entry = Find(GetMount(), path);
    if (!entry) {
        return -ENOENT;
    }
    info->fh = 0;
    if ((info->flags & O_ACCMODE) == O_RDONLY) {
        return 0;
    }
    const std::optional<layout::Location> location = layout::Parse(path);
    if (!location || !IsWritable(*location)) {
        return -EROFS;
    }
    Handle* handle = new Handle;
    handle->path = path;
    handle->location = *location;
    if (info->flags & O_TRUNC) {
        handle->dirty = true;
    } else {
        handle->text = entry->content;
    }
    info->fh = reinterpret_cast<uint64_t>(handle);
    return 0;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_OPEN_H_
