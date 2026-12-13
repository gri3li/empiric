// The operation read of FUSE: a piece of the text of a file.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_READ_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_READ_H_

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <mutex>
#include <optional>
#include <string>

#include "../mount.h"

namespace tfvfs {

// A file open for writing reads what was written to it. Otherwise the text is
// made anew for each piece: a change of the graph between two pieces gives a
// mix of the two versions, as with a file rewritten while read.
inline int Read(const char* path, char* buffer, size_t size, off_t offset, fuse_file_info* info) {
    std::string text;
    if (Handle* handle = GetHandle(info)) {
        const std::lock_guard lock(handle->mutex);
        text = handle->text;
    } else {
        const std::optional<tree::Entry> entry = Find(GetMount(), path);
        if (!entry) {
            return -ENOENT;
        }
        text = entry->content;
    }
    const size_t from = std::min(static_cast<size_t>(offset), text.size());
    const size_t n = std::min(size, text.size() - from);
    std::memcpy(buffer, text.data() + from, n);
    return static_cast<int>(n);
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_READ_H_
