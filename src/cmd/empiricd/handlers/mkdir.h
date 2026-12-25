// The operations mkdir and rmdir of FUSE: a scope, kept by a NoOp
// <scope>/.keep, in nodes/ of the graph or of a body; or a function, a
// directory of library/.

#pragma once

#include <cerrno>
#include <optional>
#include <sys/stat.h>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/graph/change_error.h"

namespace empiric::cmd::empiricd::handlers {

    inline int MkDir(const char* path, mode_t) {
        const std::optional<::empiric::inner::layout::Location> location =
            ::empiric::inner::layout::Location::Parse(path);
        if (location && location->kind == ::empiric::inner::layout::Kind::kFunctionDir) {
            return Container::Current().runner().Run("mkdir", path, [&] {
                Container::Current().functions().Make(location->function);
            });
        }
        if (!location || location->kind != ::empiric::inner::layout::Kind::kScope ||
            location->name.empty()) {
            return -EPERM;
        }

        return Container::Current().runner().Run("mkdir", path, [&] {
            Container::Current().scopes().Make(location->name, location->function);
        });
    }

    // ENOTEMPTY for a scope with nodes but its .keep, for a function with a
    // body, and for either with drafts; EBUSY for a function that is called. nodes/ of a function is of it:
    // rmdir of the function removes it.
    inline int RmDir(const char* path) {
        const std::optional<::empiric::inner::layout::Location> location =
            ::empiric::inner::layout::Location::Parse(path);
        // The drafts would be left with no directory.
        if (Container::Current().drafts().HasUnder(path)) {
            return Container::Current().runner().Run("rmdir", path, [&] {
                throw inner::graph::ChangeError(ENOTEMPTY, "there are drafts in it");
            });
        }
        if (location && location->kind == ::empiric::inner::layout::Kind::kFunctionDir) {
            return Container::Current().runner().Run("rmdir", path, [&] {
                Container::Current().functions().Remove(location->function);
            });
        }
        if (location && location->kind == ::empiric::inner::layout::Kind::kScope &&
            location->name.empty() && !location->function.empty()) {
            return Container::Current().runner().Run("rmdir", path, [&] {
                throw inner::graph::ChangeError(
                    EPERM,
                    "the body of a function goes with it: rmdir library/" + location->function
                );
            });
        }
        if (!location || location->kind != ::empiric::inner::layout::Kind::kScope ||
            location->name.empty()) {
            return -EPERM;
        }

        return Container::Current().runner().Run("rmdir", path, [&] {
            Container::Current().scopes().Remove(location->name, location->function);
        });
    }

}
