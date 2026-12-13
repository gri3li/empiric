// The operation write of FUSE: into the text of the handle, not the graph.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_WRITE_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_WRITE_H_

#include <cerrno>
#include <cstring>
#include <mutex>

#include "../mount.h"

namespace tfvfs {

inline int Write(const char*, const char* data, size_t size, off_t offset, fuse_file_info* info) {
    Handle* handle = GetHandle(info);
    if (!handle) {
        return -EBADF;
    }
    const std::lock_guard lock(handle->mutex);
    const size_t end = static_cast<size_t>(offset) + size;
    if (end > handle->text.size()) {
        handle->text.resize(end);
    }
    std::memcpy(&handle->text[static_cast<size_t>(offset)], data, size);
    handle->dirty = true;
    handle->written = true;
    return static_cast<int>(size);
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_WRITE_H_
