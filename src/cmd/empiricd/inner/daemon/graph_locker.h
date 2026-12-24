// Locks the graph to this empiricd, by a lock on its logdir, which it creates:
// a second empiricd on it would save its own copy over the edits of this one.
// Not on the graph file, which a save replaces. Held until the end of the
// process, as its descriptor stays open.
#pragma once

#include <filesystem>
#include <string>

#include "inner/log/logger.h"
#include "inner/mounts/registry.h"

namespace empiric::cmd::empiricd::inner::daemon {

    class GraphLocker {
      public:
        // What it takes must outlive it.
        GraphLocker(
            const ::empiric::inner::log::Logger& logger,
            const ::empiric::inner::mounts::Registry& mounts
        )
            : logger_(logger)
            , mounts_(mounts) {}

        // False, logged, if another empiricd holds it; a logdir that cannot be
        // made, as in a directory only for reading, is only a warning: such a
        // graph is not saved either.
        bool Lock(const std::filesystem::path& logdir, const std::string& graph) const;

      private:
        const ::empiric::inner::log::Logger& logger_;
        const ::empiric::inner::mounts::Registry& mounts_;
    };

}
