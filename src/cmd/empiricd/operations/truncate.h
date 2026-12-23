// The operation truncate of FUSE: of an open file, or of a node at once.

#pragma once

#include <cerrno>
#include <mutex>
#include <optional>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/files/mount.h"

namespace empiric::cmd::empiricd::operations {

inline int Truncate(const char* path, off_t size, fuse_file_info* info) {
    if (inner::files::Handle* handle = info ? inner::files::GetHandle(info) : nullptr) {
        const std::lock_guard lock(handle->mutex);
        handle->text.resize(static_cast<size_t>(size));
        handle->dirty = true;
        handle->written = true;
        return 0;
    }
    // A file not open, as with `truncate -s`: its text, cut, is committed.
    inner::files::Mount& mount = Container::Current().mount();
    const std::optional<tree::Entry> entry = inner::files::Find(mount, path);
    const std::optional<layout::Location> location = layout::Parse(path);
    if (!entry || !location) {
        return -ENOENT;
    }
    if (!inner::files::IsWritable(*location)) {
        return -EROFS;
    }
    inner::files::Handle handle;
    handle.path = path;
    handle.location = *location;
    handle.text = entry->content;
    handle.text.resize(static_cast<size_t>(size));
    handle.dirty = true;
    return inner::files::Commit(mount, handle);
}

} // namespace empiric::cmd::empiricd::operations
