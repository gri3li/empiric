// The operation utimens of FUSE: nothing, as the graph has no times.

#pragma once

#include <cerrno>
#include <ctime>
#include <sys/stat.h>

#include "../mount.h"

namespace empiric {

// Says yes, so that touch and cp -p work on what exists.
inline int UTimeNs(const char* path, const timespec[2], fuse_file_info*) {
    const Mount& mount = GetMount();
    return Find(mount, path) || mount.CreatingSize(path) ? 0 : -ENOENT;
}

} // namespace empiric
