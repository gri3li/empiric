// The operation rename of FUSE: renames a node or a scope, and the inputs follow.

#pragma once

#include <cerrno>
#include <linux/fs.h>
#include <optional>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/graph/definition.h"

namespace empiric::cmd::empiricd::operations {

// A node to a node, or a scope to a scope, in one area: the graph or the body
// of a function, EPERM between two; or a function to a function. A taken
// name gives EEXIST: nothing is replaced.
inline int Rename(const char* from, const char* to, unsigned int flags) {
    if (flags & RENAME_EXCHANGE) {
        return -EINVAL;
    }
    const std::optional<layout::Location> a = layout::Parse(from);
    const std::optional<layout::Location> b = layout::Parse(to);
    if (!a || !b || a->kind != b->kind) {
        return -EPERM;
    }
    inner::graph::Definition& definition = Container::Current().definition();
    if (a->kind == layout::Kind::kFunctionDir) {
        return Container::Current().runner().Run("mv", from, [&] {
            definition.RenameFunction(a->function, b->function);
        });
    }
    if (a->name.empty() || b->name.empty()) {
        return -EPERM;
    }
    // Not EXDEV: mv would copy the files then, and an input of a body is not
    // one of the graph.
    if (a->function != b->function) {
        return Container::Current().runner().Run("mv", from, [&] {
            throw inner::graph::ChangeError(
                EPERM,
                "a node moves within the graph or within one body only"
            );
        });
    }
    if (a->kind == layout::Kind::kNode) {
        return Container::Current().runner().Run("mv", from, [&] {
            definition.Rename(a->name, b->name, a->function);
        });
    }
    if (a->kind == layout::Kind::kScope) {
        return Container::Current().runner().Run("mv", from, [&] {
            definition.RenameScope(a->name, b->name, a->function);
        });
    }
    return -EPERM;
}

} // namespace empiric::cmd::empiricd::operations
