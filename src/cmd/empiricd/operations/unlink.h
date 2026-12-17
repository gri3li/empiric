// The operation unlink of FUSE: removes a node, or destroys the value of a
// resource.

#pragma once

#include <cerrno>
#include <optional>
#include <sys/stat.h>

#include "../mount.h"
#include "resources/resources.h"

namespace empiric {

// EBUSY for a node that is an input of another. A resource stays in
// resources/ while the definition declares it: then it has no value, and its open
// gives ENODATA.
inline int Unlink(const char* path) {
    const std::optional<layout::Location> location = layout::Parse(path);
    if (location && InFunctions(*location)) {
        return -EROFS;
    }
    if (location && location->kind == layout::Kind::kResources) {
        Mount& mount = GetMount();
        const std::optional<tree::Entry> entry = Find(mount, path);
        if (entry && S_ISDIR(entry->mode)) {
            return -EISDIR;
        }
        const std::optional<tensorflow::NodeDef> declaration = Declaration(mount, location->name);
        if (!entry || !declaration) {
            return -ENOENT;
        }
        return Change("rm", path, [&] {
            resources::Destroy(mount.info.server, location->name, *declaration);
        });
    }
    if (!location || location->kind != layout::Kind::kNode) {
        return -EPERM;
    }
    return Change("rm", path, [&] { GetMount().definition.Remove(location->name); });
}

} // namespace empiric
