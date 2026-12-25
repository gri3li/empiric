// The operation read of FUSE: a piece of the text of a file.

#pragma once

#include <algorithm>
#include <cerrno>
#include <cstring>
#include <mutex>
#include <string>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/files/handle.h"

namespace empiric::cmd::empiricd::handlers {

    // Each open file has a handle (open.h): a file open for reading reads the
    // text it had at open(), one open for writing what was written to it.
    inline int Read(const char*, char* buffer, size_t size, off_t offset, fuse_file_info* info) {
        const inner::files::Handle* handle = inner::files::Handle::Of(info);
        if (!handle) {
            return -EBADF;
        }
        const inner::files::DraftStore::Draft* draft = handle->draft.get();
        const std::lock_guard lock(draft ? draft->mutex : handle->mutex);
        const std::string& text = draft ? draft->text : handle->text;
        const size_t from = std::min(static_cast<size_t>(offset), text.size());
        const size_t n = std::min(size, text.size() - from);
        // NOLINTNEXTLINE(bugprone-not-null-terminated-result): the bytes of a file
        std::memcpy(buffer, text.data() + from, n);

        return static_cast<int>(n);
    }

}
