// The operation release of FUSE: the end of a handle.

#pragma once

#include "../mount.h"

namespace empiric {

// flush() has committed what was written; what is left, such as a file only
// emptied by O_TRUNC, is committed here, with no one to tell of an error but
// the log.
inline int Release(const char*, fuse_file_info* info) {
    Handle* handle = GetHandle(info);
    if (!handle) {
        return 0;
    }
    if (handle->reading) {
        delete handle;
        return 0;
    }
    Mount& mount = GetMount();
    Commit(mount, *handle);
    mount.Created(handle->path);
    delete handle;
    return 0;
}

} // namespace empiric
