// The operation read of FUSE: a piece of the text of a file.

#pragma once

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <mutex>
#include <string>

#include "../mount.h"

namespace empiric {

// Each open file has a handle (open.h): a file open for reading reads the
// text it had at open(), one open for writing what was written to it.
inline int Read(const char*, char* buffer, size_t size, off_t offset, fuse_file_info* info) {
    const Handle* handle = GetHandle(info);
    if (!handle) {
        return -EBADF;
    }
    const std::lock_guard lock(handle->mutex);
    const std::string& text = handle->text;
    const size_t from = std::min(static_cast<size_t>(offset), text.size());
    const size_t n = std::min(size, text.size() - from);
    std::memcpy(buffer, text.data() + from, n);
    return static_cast<int>(n);
}

} // namespace empiric
