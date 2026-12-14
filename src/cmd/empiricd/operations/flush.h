// The operations flush and fsync of FUSE: they commit the text of a handle.

#pragma once

#include "../mount.h"

namespace empiric {

// At each close(): its error is the one close() gives. Only what was written
// to is committed here; see mount.h.
inline int Flush(const char*, fuse_file_info* info) {
    Handle* handle = GetHandle(info);
    return handle ? Commit(GetMount(), *handle, true) : 0;
}

// As editors do before close(): the change is saved once committed.
inline int FSync(const char*, int, fuse_file_info* info) {
    Handle* handle = GetHandle(info);
    return handle ? Commit(GetMount(), *handle) : 0;
}

} // namespace empiric
