// The operation readdir of FUSE: the names in a directory.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_READDIR_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_READDIR_H_

#include <sys/stat.h>

#include <cerrno>
#include <optional>
#include <shared_mutex>
#include <string>

#include "../fuse_api.h"
#include "../state.h"
#include "tree/tree.h"

namespace tfvfs {

inline int ReadDir(
    const char* path,
    void* buffer,
    fuse_fill_dir_t fill,
    off_t,
    fuse_file_info*,
    fuse_readdir_flags
) {
    const State& state = *static_cast<const State*>(fuse_get_context()->private_data);
    const std::shared_lock lock(state.mutex);
    const std::optional<tree::Entry> dir = tree::Resolve(state.graph, path, true);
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
