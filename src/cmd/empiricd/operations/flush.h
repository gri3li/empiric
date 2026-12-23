// The operations flush and fsync of FUSE: they commit the text of a handle.

#pragma once

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/files/mount.h"

namespace empiric::cmd::empiricd::operations {

// At each close(): its error is the one close() gives. Only what was written
// to is committed here; see mount.h.
inline int Flush(const char*, fuse_file_info* info) {
    inner::files::Handle* handle = inner::files::GetHandle(info);
    return handle ? inner::files::Commit(Container::Current().mount(), *handle, true) : 0;
}

// As editors do before close(): the change is saved once committed.
inline int FSync(const char*, int, fuse_file_info* info) {
    inner::files::Handle* handle = inner::files::GetHandle(info);
    return handle ? inner::files::Commit(Container::Current().mount(), *handle) : 0;
}

} // namespace empiric::cmd::empiricd::operations
