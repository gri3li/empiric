// The operation rename of FUSE: renames a node or a scope, and the inputs follow.

#ifndef TFVFS_CMD_TFVFSD_OPERATIONS_RENAME_H_
#define TFVFS_CMD_TFVFSD_OPERATIONS_RENAME_H_

#include <linux/fs.h>

#include <cerrno>
#include <optional>

#include "../mount.h"

namespace tfvfs {

// A node to a node, or a scope to a scope, in the graph. A taken name gives
// EEXIST: nothing is replaced.
inline int Rename(const char* from, const char* to, unsigned int flags) {
    if (flags & RENAME_EXCHANGE) {
        return -EINVAL;
    }
    const std::optional<layout::Location> a = layout::Parse(from);
    const std::optional<layout::Location> b = layout::Parse(to);
    if ((a && InFunctions(*a)) || (b && InFunctions(*b))) {
        return -EROFS;
    }
    if (!a || !b || a->kind != b->kind || a->name.empty() || b->name.empty()) {
        return -EPERM;
    }
    Model& model = GetMount().model;
    if (a->kind == layout::Kind::kNode) {
        return Change("mv", from, [&] { model.Rename(a->name, b->name); });
    }
    if (a->kind == layout::Kind::kScope) {
        return Change("mv", from, [&] { model.RenameScope(a->name, b->name); });
    }
    return -EPERM;
}

} // namespace tfvfs

#endif // TFVFS_CMD_TFVFSD_OPERATIONS_RENAME_H_
