// The operation utimens of FUSE: nothing, as the graph has no times.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_UTIMENS_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_UTIMENS_H_

#include <sys/stat.h>

#include <cerrno>
#include <ctime>

#include "../mount.h"

namespace tfvfs {

// Says yes, so that touch and cp -p work on what exists.
inline int UTimeNs(const char* path, const timespec[2], fuse_file_info*) {
    const Mount& mount = GetMount();
    return Find(mount, path) || mount.CreatingSize(path) ? 0 : -ENOENT;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_UTIMENS_H_
