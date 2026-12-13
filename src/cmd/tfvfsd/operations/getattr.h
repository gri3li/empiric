// The operation getattr of FUSE: the type, the rights and the size of an entry.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_GETATTR_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_GETATTR_H_

#include <sys/stat.h>

#include <cerrno>
#include <optional>

#include "../mount.h"

namespace tfvfs {

inline int GetAttr(const char* path, struct stat* st, fuse_file_info*) {
    const Mount& mount = GetMount();
    *st = {};
    st->st_nlink = 1;
    const std::optional<tree::Entry> entry = Find(mount, path);
    if (!entry) {
        // A file being made is there for its opener until it is closed.
        const std::optional<size_t> size = mount.CreatingSize(path);
        if (!size) {
            return -ENOENT;
        }
        st->st_mode = S_IFREG | 0644;
        st->st_size = static_cast<off_t>(*size);
        return 0;
    }
    st->st_mode = entry->mode;
    st->st_nlink = S_ISDIR(entry->mode) ? 2 : 1;
    st->st_size = static_cast<off_t>(entry->content.size());
    return 0;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_GETATTR_H_
