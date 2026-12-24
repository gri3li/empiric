// The operation rename of FUSE: renames a node or a scope, and the inputs follow.

#pragma once

#include <cerrno>
#include <linux/fs.h>
#include <optional>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/graph/change_error.h"

namespace empiric::cmd::empiricd::handlers {

    // A node to a node, or a scope to a scope, in one area: the graph or the body
    // of a function, EPERM between two; or a function to a function. A taken
    // name gives EEXIST: nothing is replaced.
    inline int Rename(const char* from, const char* to, unsigned int flags) {
        if (flags & RENAME_EXCHANGE) {
            return -EINVAL;
        }
        const std::optional<::empiric::inner::layout::Location> a =
            ::empiric::inner::layout::Location::Parse(from);
        const std::optional<::empiric::inner::layout::Location> b =
            ::empiric::inner::layout::Location::Parse(to);
        if (!a || !b || a->kind != b->kind) {
            return -EPERM;
        }
        const Container& container = Container::Current();
        if (a->kind == ::empiric::inner::layout::Kind::kFunctionDir) {
            return Container::Current().runner().Run("mv", from, [&] {
                container.functions().Rename(a->function, b->function);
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
        if (a->kind == ::empiric::inner::layout::Kind::kNode) {
            return Container::Current().runner().Run("mv", from, [&] {
                container.nodes().Rename(a->name, b->name, a->function);
            });
        }
        if (a->kind == ::empiric::inner::layout::Kind::kScope) {
            return Container::Current().runner().Run("mv", from, [&] {
                container.scopes().Rename(a->name, b->name, a->function);
            });
        }

        return -EPERM;
    }

}
