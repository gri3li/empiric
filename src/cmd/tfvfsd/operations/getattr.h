// The operation getattr of FUSE: the type and the size of an entry.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_GETATTR_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_GETATTR_H_

#include <sys/stat.h>

#include <cerrno>
#include <optional>

#include "../fuse_api.h"
#include "../model.h"
#include "tree/tree.h"

namespace tfvfs {

inline int GetAttr(const char* path, struct stat* st, fuse_file_info*) {
    const Model& model = *static_cast<const Model*>(fuse_get_context()->private_data);
    const std::optional<tree::Entry> entry = model.Read(
        [&](const graph::Graph& graph) { return tree::Resolve(graph, path, false); }
    );
    if (!entry) {
        return -ENOENT;
    }
    *st = {};
    st->st_mode = entry->mode;
    st->st_nlink = S_ISDIR(entry->mode) ? 2 : 1;
    st->st_size = static_cast<off_t>(entry->content.size());
    return 0;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_GETATTR_H_
