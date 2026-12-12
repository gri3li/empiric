// The operation readlink of FUSE: the target of a link.

#ifndef TFVFS_CMD_TFVFS_OPERATIONS_READLINK_H_
#define TFVFS_CMD_TFVFS_OPERATIONS_READLINK_H_

#include <sys/stat.h>

#include <algorithm>
#include <cerrno>
#include <cstring>

#include "../fuse_api.h"
#include "../tree.h"

namespace tfvfs {

inline int ReadLink(const char* path, char* buffer, size_t size) {
    const Entry* entry = Find(path);
    if (entry == nullptr || !S_ISLNK(entry->mode) || size == 0) {
        return -ENOENT;
    }
    // Cut to the buffer, with the null at the end.
    const size_t n = std::min(size - 1, entry->content.size());
    std::memcpy(buffer, entry->content.data(), n);
    buffer[n] = '\0';
    return 0;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFS_OPERATIONS_READLINK_H_
