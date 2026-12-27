// The operation utimens of FUSE: the time of a node, as touch sets it.

#pragma once

#include <cerrno>
#include <cstdint>
#include <ctime>
#include <optional>
#include <sys/stat.h>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/inner/graph/node_times.h"

namespace empiric::cmd::empiricd::handlers {

    // Sets the time of a node, of nodes/ or of a body, until the end of the mount
    // (inner::graph::NodeTimes): UTIME_NOW is now, UTIME_OMIT leaves it. The access time is not kept. The rest has the times
    // of the graph and says yes, so that touch and cp -p work on what exists.
    inline int UTimeNs(const char* path, const timespec times[2], fuse_file_info*) {
        Container& container = Container::Current();
        if (const auto draft = container.drafts().Find(path)) {
            const std::lock_guard lock(draft->mutex);
            if (!times || times[1].tv_nsec == UTIME_NOW) {
                draft->mtime = inner::graph::NodeTimes::Now();
            } else if (times[1].tv_nsec != UTIME_OMIT) {
                draft->mtime = static_cast<int64_t>(times[1].tv_sec) * 1'000'000'000 +
                    times[1].tv_nsec;
            }

            return 0;
        }
        if (!container.reader().Find(path)) {
            return container.creating().Size(path) ? 0 : -ENOENT;
        }
        const std::optional<::empiric::inner::layout::Location> location =
            ::empiric::inner::layout::Location::Parse(path);
        if (!location || location->kind != ::empiric::inner::layout::Kind::kNode) {
            return 0;
        }
        // No times is now, as for touch.
        const timespec modify = times ? times[1] : timespec{0, UTIME_NOW};
        if (modify.tv_nsec == UTIME_OMIT) {
            return 0;
        }
        const int64_t time = modify.tv_nsec == UTIME_NOW
            ? inner::graph::NodeTimes::Now()
            : static_cast<int64_t>(modify.tv_sec) * 1'000'000'000 + modify.tv_nsec;

        return container.runner().Run("touch", path, [&] {
            container.nodes().Touch(location->name, time, location->function);
        });
    }

}
