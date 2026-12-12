// The operation readdir of FUSE: the names in a directory.

#ifndef TFVFS_CMD_TFVFS_OPERATIONS_READDIR_H_
#define TFVFS_CMD_TFVFS_OPERATIONS_READDIR_H_

#include <sys/stat.h>

#include <cerrno>
#include <cstring>
#include <string>

#include "../fuse_api.h"
#include "../tree.h"

namespace tfvfs {

inline int ReadDir(
    const char* path,
    void* buffer,
    fuse_fill_dir_t fill,
    off_t,
    fuse_file_info*,
    fuse_readdir_flags
) {
    const Entry* dir = Find(path);
    if (dir == nullptr || !S_ISDIR(dir->mode)) {
        return -ENOENT;
    }
    fill(buffer, ".", nullptr, 0, fuse_fill_dir_flags{});
    fill(buffer, "..", nullptr, 0, fuse_fill_dir_flags{});
    // The entries of a directory are next to each other in g_tree.
    const std::string prefix = std::strcmp(path, "/") == 0 ? "/" : std::string(path) + "/";
    for (auto it = g_tree.lower_bound(prefix);
         it != g_tree.end() && it->first.compare(0, prefix.size(), prefix) == 0;
         ++it) {
        const std::string name = it->first.substr(prefix.size());
        if (!name.empty() && name.find('/') == std::string::npos) {
            fill(buffer, name.c_str(), nullptr, 0, fuse_fill_dir_flags{});
        }
    }
    return 0;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFS_OPERATIONS_READDIR_H_
