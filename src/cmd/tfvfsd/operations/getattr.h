// The operation getattr of FUSE: the type and the size of an entry.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_GETATTR_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_GETATTR_H_

#include <sys/stat.h>

#include <cerrno>
#include <optional>
#include <shared_mutex>

#include "../fuse_api.h"
#include "../state.h"
#include "tree/tree.h"

namespace tfvfs {

inline int GetAttr(const char* path, struct stat* st, fuse_file_info*) {
    const State& state = *static_cast<const State*>(fuse_get_context()->private_data);
    const std::shared_lock lock(state.mutex);
    const std::optional<tree::Entry> entry = tree::Resolve(state.graph, path, false);
    if (!entry) {
        return -ENOENT;
    }
    *st = {};
    st->st_mode = entry->mode;
    st->st_nlink = S_ISDIR(entry->mode) ? 2 : 1;
    st->st_size = static_cast<off_t>(entry->content.size());
    return 0;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_GETATTR_H_
