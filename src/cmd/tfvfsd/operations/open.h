// The operation open of FUSE: for writing, a handle with the text of the file;
// for reading a resource, a handle with its value.

#pragma once

#include <cerrno>
#include <cstdint>
#include <fcntl.h>
#include <optional>
#include <string>
#include <sys/stat.h>
#include <utility>

#include "../mount.h"
#include "data/data.h"

namespace tfvfs {
namespace detail {

// The value of the resource `name`, read from the data once, for this open.
// ENODATA when the server has no value.
inline int OpenResource(const char* path, const layout::Location& location, fuse_file_info* info) {
    Mount& mount = GetMount();
    const std::optional<tensorflow::NodeDef> declaration = Declaration(mount, location.name);
    if (!declaration) {
        return -ENOENT;
    }
    std::optional<std::string> value;
    const int code = Change("read", path, [&] {
        value = data::Read(mount.target, location.name, *declaration);
    });
    if (code != 0) {
        return code;
    }
    if (!value) {
        return -ENODATA;
    }
    Handle* handle = new Handle;
    handle->path = path;
    handle->location = location;
    handle->text = std::move(*value);
    info->fh = reinterpret_cast<uint64_t>(handle);
    // The size of the file is 0, as in /proc: the kernel reads it to the end.
    info->direct_io = 1;
    return 0;
}

} // namespace detail

inline int Open(const char* path, fuse_file_info* info) {
    const std::optional<tree::Entry> entry = Find(GetMount(), path);
    if (!entry) {
        return -ENOENT;
    }
    info->fh = 0;
    const std::optional<layout::Location> location = layout::Parse(path);
    if ((info->flags & O_ACCMODE) == O_RDONLY) {
        if (location && location->kind == layout::Kind::kResources && S_ISREG(entry->mode)) {
            return detail::OpenResource(path, *location, info);
        }
        return 0;
    }
    if (!location || !IsWritable(*location)) {
        return -EROFS;
    }
    Handle* handle = new Handle;
    handle->path = path;
    handle->location = *location;
    if (info->flags & O_TRUNC) {
        handle->dirty = true;
    } else {
        handle->text = entry->content;
    }
    info->fh = reinterpret_cast<uint64_t>(handle);
    return 0;
}

} // namespace tfvfs
