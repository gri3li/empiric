// The operation truncate of FUSE: of an open file, or of a node at once.

#pragma once

#include <cerrno>
#include <mutex>
#include <optional>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/files/handle.h"

namespace empiric::cmd::empiricd::handlers {

    inline int Truncate(const char* path, off_t size, fuse_file_info* info) {
        if (inner::files::Handle* handle = info ? inner::files::Handle::Of(info) : nullptr) {
            const std::lock_guard lock(handle->mutex);
            handle->text.resize(static_cast<size_t>(size));
            handle->dirty = true;
            handle->written = true;

            return 0;
        }
        // A file not open, as with `truncate -s`: its text, cut, is committed.
        const Container& container = Container::Current();
        const std::optional<inner::files::Entry> entry = container.reader().Find(path);
        const std::optional<::empiric::inner::layout::Location> location =
            ::empiric::inner::layout::Location::Parse(path);
        if (!entry || !location) {
            return -ENOENT;
        }
        if (!inner::files::Handle::IsWritable(*location)) {
            return -EROFS;
        }
        inner::files::Handle handle;
        handle.path = path;
        handle.location = *location;
        handle.text = entry->content;
        handle.text.resize(static_cast<size_t>(size));
        handle.dirty = true;

        return container.committer().Commit(handle);
    }

}
