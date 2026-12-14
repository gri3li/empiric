// The operation rename of FUSE: renames a node or a scope, and the inputs follow.

#pragma once

#include <cerrno>
#include <linux/fs.h>
#include <optional>

#include "../mount.h"

namespace empiric {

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
    Definition& definition = GetMount().definition;
    if (a->kind == layout::Kind::kNode) {
        return Change("mv", from, [&] { definition.Rename(a->name, b->name); });
    }
    if (a->kind == layout::Kind::kScope) {
        return Change("mv", from, [&] { definition.RenameScope(a->name, b->name); });
    }
    return -EPERM;
}

} // namespace empiric
