// The operation readdir of FUSE: the names in a directory.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_READDIR_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_READDIR_H_

#include <sys/stat.h>

#include <cerrno>
#include <optional>
#include <string>

#include "../mount.h"

namespace tfvfs {

inline int ReadDir(
    const char* path,
    void* buffer,
    fuse_fill_dir_t fill,
    off_t,
    fuse_file_info*,
    fuse_readdir_flags
) {
    const std::optional<tree::Entry> dir = Find(GetMount(), path, true);
    if (!dir || !S_ISDIR(dir->mode)) {
        return -ENOENT;
    }
    fill(buffer, ".", nullptr, 0, fuse_fill_dir_flags{});
    fill(buffer, "..", nullptr, 0, fuse_fill_dir_flags{});
    for (const std::string& name : dir->names) {
        fill(buffer, name.c_str(), nullptr, 0, fuse_fill_dir_flags{});
    }
    return 0;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_READDIR_H_
