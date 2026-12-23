// The operations mkdir and rmdir of FUSE: a scope, kept by a NoOp
// <scope>/.keep, in nodes/ of the graph or of a body; or a function, a
// directory of library/.

#pragma once

#include <cerrno>
#include <optional>
#include <sys/stat.h>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/graph/definition.h"

namespace empiric::cmd::empiricd::operations {

inline int MkDir(const char* path, mode_t) {
    const std::optional<layout::Location> location = layout::Parse(path);
    if (location && location->kind == layout::Kind::kFunctionDir) {
        return Container::Current().runner().Run("mkdir", path, [&] {
            Container::Current().definition().MakeFunction(location->function);
        });
    }
    if (!location || location->kind != layout::Kind::kScope || location->name.empty()) {
        return -EPERM;
    }
    return Container::Current().runner().Run("mkdir", path, [&] {
        Container::Current().definition().MakeScope(location->name, location->function);
    });
}

// ENOTEMPTY for a scope with nodes but its .keep, and for a function with a
// body; EBUSY for a function that is called. nodes/ of a function is of it:
// rmdir of the function removes it.
inline int RmDir(const char* path) {
    const std::optional<layout::Location> location = layout::Parse(path);
    if (location && location->kind == layout::Kind::kFunctionDir) {
        return Container::Current().runner().Run("rmdir", path, [&] {
            Container::Current().definition().RemoveFunction(location->function);
        });
    }
    if (location && location->kind == layout::Kind::kScope && location->name.empty() &&
        !location->function.empty()) {
        return Container::Current().runner().Run("rmdir", path, [&] {
            throw inner::graph::ChangeError(
                EPERM,
                "the body of a function goes with it: rmdir library/" + location->function
            );
        });
    }
    if (!location || location->kind != layout::Kind::kScope || location->name.empty()) {
        return -EPERM;
    }
    return Container::Current().runner().Run("rmdir", path, [&] {
        Container::Current().definition().RemoveScope(location->name, location->function);
    });
}

} // namespace empiric::cmd::empiricd::operations
