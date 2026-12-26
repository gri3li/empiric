// The operation create of FUSE: a new node, committed when it is closed.

#pragma once

#include <cerrno>
#include <optional>
#include <sys/stat.h>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/files/handle.h"

namespace empiric::cmd::empiricd::handlers {

    // A node, a .pbtxt in nodes/ of the graph or of the body of a function, or a
    // draft beside them or beside the file of a function. Any other file is refused,
    // as there is no place for it.
    inline int Create(const char* path, mode_t, fuse_file_info* info) {
        const std::optional<::empiric::inner::layout::Location> location =
            ::empiric::inner::layout::Location::Parse(path);
        if (location && inner::files::DraftStore::IsDraftPath(location)) {
            inner::files::Handle* handle = new inner::files::Handle;
            handle->path = path;
            handle->location = *location;
            handle->draft = Container::Current().drafts().Make(path);
            handle->Keep(info);

            return 0;
        }
        if (!location || location->kind != ::empiric::inner::layout::Kind::kNode) {
            return -EPERM;
        }
        inner::files::Handle* handle = new inner::files::Handle;
        handle->path = path;
        handle->location = *location;
        handle->dirty = true;
        Container::Current().creating().Add(path, handle);
        handle->Keep(info);

        return 0;
    }

}
