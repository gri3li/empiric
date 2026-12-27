// The operation write of FUSE: into the text of the handle, not the graph.

#pragma once

#include <cerrno>
#include <cstring>
#include <mutex>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/files/handle.h"
#include "cmd/empiricd/inner/graph/node_times.h"

namespace empiric::cmd::empiricd::handlers {

    inline int Write(
        const char*,
        const char* data,
        size_t size,
        off_t offset,
        fuse_file_info* info
    ) {
        inner::files::Handle* handle = inner::files::Handle::Of(info);
        if (!handle) {
            return -EBADF;
        }
        const size_t end = static_cast<size_t>(offset) + size;
        if (inner::files::DraftStore::Draft* draft = handle->draft.get()) {
            if (end > inner::files::DraftStore::kMaxSize) {
                return -EFBIG;
            }
            const std::lock_guard lock(draft->mutex);
            if (end > draft->text.size()) {
                draft->text.resize(end);
            }
            std::memcpy(&draft->text[static_cast<size_t>(offset)], data, size);
            draft->mtime = inner::graph::NodeTimes::Now();

            return static_cast<int>(size);
        }
        const std::lock_guard lock(handle->mutex);
        if (end > handle->text.size()) {
            handle->text.resize(end);
        }
        std::memcpy(&handle->text[static_cast<size_t>(offset)], data, size);
        handle->dirty = true;
        handle->written = true;

        return static_cast<int>(size);
    }

}
