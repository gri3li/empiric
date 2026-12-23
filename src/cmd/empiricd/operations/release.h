// The operation release of FUSE: the end of a handle.

#pragma once

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/files/mount.h"

namespace empiric::cmd::empiricd::operations {

// flush() has committed what was written; what is left, such as a file only
// emptied by O_TRUNC, is committed here, with no one to tell of an error but
// the log.
inline int Release(const char*, fuse_file_info* info) {
    inner::files::Handle* handle = inner::files::GetHandle(info);
    if (!handle) {
        return 0;
    }
    if (handle->reading) {
        delete handle;
        return 0;
    }
    inner::files::Mount& mount = Container::Current().mount();
    inner::files::Commit(mount, *handle);
    mount.Created(handle->path);
    delete handle;
    return 0;
}

} // namespace empiric::cmd::empiricd::operations
