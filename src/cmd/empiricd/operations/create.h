// The operation create of FUSE: a new node, committed when it is closed.

#pragma once

#include <cerrno>
#include <cstdint>
#include <optional>
#include <sys/stat.h>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/files/mount.h"

namespace empiric::cmd::empiricd::operations {

// Only a node is made: a .pbtxt in nodes/, of the graph or of the body of a
// function. Any other file is refused, as the graph has no place for it.
inline int Create(const char* path, mode_t, fuse_file_info* info) {
    const std::optional<layout::Location> location = layout::Parse(path);
    if (!location || location->kind != layout::Kind::kNode) {
        return -EPERM;
    }
    inner::files::Handle* handle = new inner::files::Handle;
    handle->path = path;
    handle->location = *location;
    handle->dirty = true;
    Container::Current().mount().Creating(path, handle);
    info->fh = reinterpret_cast<uint64_t>(handle);
    return 0;
}

} // namespace empiric::cmd::empiricd::operations
