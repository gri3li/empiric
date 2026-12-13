// The operation readlink of FUSE: the target of a link.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_READLINK_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_READLINK_H_

#include <sys/stat.h>

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <optional>
#include <shared_mutex>

#include "../fuse_api.h"
#include "../state.h"
#include "../tree.h"

namespace tfvfs {

inline int ReadLink(const char* path, char* buffer, size_t size) {
    const State& state = *static_cast<const State*>(fuse_get_context()->private_data);
    const std::shared_lock lock(state.mutex);
    const std::optional<Entry> entry = Resolve(state.graph, path, false);
    if (!entry || !S_ISLNK(entry->mode) || size == 0) {
        return -ENOENT;
    }
    // Cut to the buffer, with the null at the end.
    const size_t n = std::min(size - 1, entry->content.size());
    std::memcpy(buffer, entry->content.data(), n);
    buffer[n] = '\0';
    return 0;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_READLINK_H_
