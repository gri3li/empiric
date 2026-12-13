// The operation truncate of FUSE: of an open file, or of a node at once.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_TRUNCATE_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_TRUNCATE_H_

#include <cerrno>
#include <mutex>
#include <optional>

#include "../mount.h"

namespace tfvfs {

inline int Truncate(const char* path, off_t size, fuse_file_info* info) {
    if (Handle* handle = info ? GetHandle(info) : nullptr) {
        const std::lock_guard lock(handle->mutex);
        handle->text.resize(static_cast<size_t>(size));
        handle->dirty = true;
        handle->written = true;
        return 0;
    }
    // A file not open, as with `truncate -s`: its text, cut, is committed.
    Mount& mount = GetMount();
    const std::optional<tree::Entry> entry = Find(mount, path);
    const std::optional<layout::Location> location = layout::Parse(path);
    if (!entry || !location) {
        return -ENOENT;
    }
    if (!IsWritable(*location)) {
        return -EROFS;
    }
    Handle handle;
    handle.path = path;
    handle.location = *location;
    handle.text = entry->content;
    handle.text.resize(static_cast<size_t>(size));
    handle.dirty = true;
    return Commit(mount, handle);
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_TRUNCATE_H_
