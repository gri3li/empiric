// The operations flush and fsync of FUSE: they commit the text of a handle.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_FLUSH_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_FLUSH_H_

#include "../mount.h"

namespace tfvfs {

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

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_FLUSH_H_
