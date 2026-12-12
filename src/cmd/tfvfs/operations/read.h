// The operation read of FUSE: a piece of the text of a file.

#ifndef TFVFS_CMD_TFVFS_OPERATIONS_READ_H_
#define TFVFS_CMD_TFVFS_OPERATIONS_READ_H_

#include <algorithm>
#include <cerrno>
#include <cstring>

#include "../fuse_api.h"
#include "../tree.h"

namespace tfvfs {

inline int Read(const char* path, char* buffer, size_t size, off_t offset, fuse_file_info*) {
    const Entry* entry = Find(path);
    if (entry == nullptr) {
        return -ENOENT;
    }
    const size_t length = entry->content.size();
    const size_t from = std::min(static_cast<size_t>(offset), length);
    const size_t n = std::min(size, length - from);
    std::memcpy(buffer, entry->content.data() + from, n);
    return static_cast<int>(n);
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFS_OPERATIONS_READ_H_
