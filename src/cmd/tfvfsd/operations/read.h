// The operation read of FUSE: a piece of the text of a file.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_READ_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_READ_H_

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <optional>
#include <shared_mutex>

#include "../fuse_api.h"
#include "../state.h"
#include "tree/tree.h"

namespace tfvfs {

// The text is made anew for each piece: a change of the graph between two
// pieces gives a mix of the two versions, as with a file rewritten while read.
inline int Read(const char* path, char* buffer, size_t size, off_t offset, fuse_file_info*) {
    const State& state = *static_cast<const State*>(fuse_get_context()->private_data);
    const std::shared_lock lock(state.mutex);
    const std::optional<tree::Entry> entry = tree::Resolve(state.graph, path, false);
    if (!entry) {
        return -ENOENT;
    }
    const size_t length = entry->content.size();
    const size_t from = std::min(static_cast<size_t>(offset), length);
    const size_t n = std::min(size, length - from);
    std::memcpy(buffer, entry->content.data() + from, n);
    return static_cast<int>(n);
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_READ_H_
