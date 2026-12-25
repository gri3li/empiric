// The operation unlink of FUSE: removes a node or a draft, or destroys the
// value of a resource.

#pragma once

#include <cerrno>
#include <optional>
#include <sys/stat.h>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/graph/change_error.h"
#include "cmd/empiricd/inner/resources/remover.h"

namespace empiric::cmd::empiricd::handlers {

    // EBUSY for a node that is an input of another. A resource stays in
    // resources/ while the definition declares it: then it has no value, and its open
    // gives ENODATA.
    inline int Unlink(const char* path) {
        if (Container::Current().drafts().Remove(path)) {
            return 0;
        }
        const std::optional<::empiric::inner::layout::Location> location =
            ::empiric::inner::layout::Location::Parse(path);
        if (location && location->kind == ::empiric::inner::layout::Kind::kFunction) {
            return Container::Current().runner().Run("rm", path, [&] {
                throw inner::graph::ChangeError(
                    EPERM,
                    "the file of a function goes with it: rmdir library/" + location->function
                );
            });
        }
        if (location && location->kind == ::empiric::inner::layout::Kind::kResources) {
            Container& container = Container::Current();
            const std::optional<inner::files::Entry> entry = container.reader().Find(path);
            if (entry && S_ISDIR(entry->mode)) {
                return -EISDIR;
            }
            const std::optional<tensorflow::NodeDef> declaration = container.reader().Declaration(
                location->name
            );
            if (!entry || !declaration) {
                return -ENOENT;
            }

            return Container::Current().runner().Run("rm", path, [&] {
                container.remover().Remove(container.info().server, location->name, *declaration);
            });
        }
        if (!location || location->kind != ::empiric::inner::layout::Kind::kNode) {
            return -EPERM;
        }

        return Container::Current().runner().Run("rm", path, [&] {
            Container::Current().nodes().Remove(location->name, location->function);
        });
    }

}
