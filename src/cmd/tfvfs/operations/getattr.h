// The operation getattr of FUSE: the type and the size of an entry.

#ifndef TFVFS_CMD_TFVFS_OPERATIONS_GETATTR_H_
#define TFVFS_CMD_TFVFS_OPERATIONS_GETATTR_H_

#include <sys/stat.h>

#include <cerrno>

#include "../fuse_api.h"
#include "../tree.h"

namespace tfvfs {

inline int GetAttr(const char* path, struct stat* st, fuse_file_info*) {
    const Entry* entry = Find(path);
    if (entry == nullptr) {
        return -ENOENT;
    }
    *st = {};
    st->st_mode = entry->mode;
    st->st_nlink = S_ISDIR(entry->mode) ? 2 : 1;
    st->st_size = static_cast<off_t>(entry->content.size());
    return 0;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFS_OPERATIONS_GETATTR_H_
