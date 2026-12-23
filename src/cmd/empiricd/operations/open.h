// The operation open of FUSE: a handle with the text of the file, made once.
// For reading it is the text at open(), or the value of a resource; for
// writing, the text to change.

#pragma once

#include <cerrno>
#include <cstdint>
#include <fcntl.h>
#include <optional>
#include <string>
#include <sys/stat.h>
#include <utility>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/files/mount.h"
#include "resources/resources.h"

namespace empiric::cmd::empiricd::operations {
namespace detail {

// A handle open for reading `text`. The file is read with direct_io: the
// kernel reads to the end of the text and not to the size of getattr, which
// is of the graph as it is now, or 0 for a resource, as in /proc.
inline int OpenReading(
    const char* path,
    const layout::Location& location,
    std::string text,
    fuse_file_info* info
) {
    inner::files::Handle* handle = new inner::files::Handle;
    handle->path = path;
    handle->location = location;
    handle->text = std::move(text);
    handle->reading = true;
    info->fh = reinterpret_cast<uint64_t>(handle);
    info->direct_io = 1;
    return 0;
}

// The value of the resource `name`, read from the server once, for this open.
// ENODATA when the server has no value.
inline int OpenResource(const char* path, const layout::Location& location, fuse_file_info* info) {
    inner::files::Mount& mount = Container::Current().mount();
    const std::optional<tensorflow::NodeDef> declaration =
        inner::files::Declaration(mount, location.name);
    if (!declaration) {
        return -ENOENT;
    }
    std::optional<std::string> value;
    const int code = inner::files::Change("read", path, [&] {
        value = resources::Read(mount.info.server, location.name, *declaration);
    });
    if (code != 0) {
        return code;
    }
    if (!value) {
        return -ENODATA;
    }
    return OpenReading(path, location, std::move(*value), info);
}

} // namespace detail

inline int Open(const char* path, fuse_file_info* info) {
    const std::optional<tree::Entry> entry = inner::files::Find(Container::Current().mount(), path);
    if (!entry) {
        return -ENOENT;
    }
    info->fh = 0;
    const std::optional<layout::Location> location = layout::Parse(path);
    if ((info->flags & O_ACCMODE) == O_RDONLY) {
        if (location && location->kind == layout::Kind::kResources && S_ISREG(entry->mode)) {
            return detail::OpenResource(path, *location, info);
        }
        // A snapshot: a change of the graph while the file is read is not in it.
        return detail::OpenReading(
            path,
            location.value_or(layout::Location{}),
            entry->content,
            info
        );
    }
    if (!location || !inner::files::IsWritable(*location)) {
        return -EROFS;
    }
    inner::files::Handle* handle = new inner::files::Handle;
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

} // namespace empiric::cmd::empiricd::operations
