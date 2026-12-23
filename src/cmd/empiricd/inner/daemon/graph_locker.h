// Locks the graph to this empiricd, by a lock on its logdir, which it creates:
// a second empiricd on it would save its own copy over the edits of this one.
// Not on the graph file, which a save replaces. Held until the end of the
// process, as its descriptor stays open.
#pragma once

#include <filesystem>
#include <string>

#include "inner/log/logger.h"

namespace empiric::cmd::empiricd::inner::daemon {

class GraphLocker {
public:
    // `logger` must outlive it.
    explicit GraphLocker(const ::empiric::inner::log::Logger& logger)
        : logger_(logger) {}

    // False, logged, if another empiricd holds it; a logdir that cannot be
    // made, as in a directory only for reading, is only a warning: such a
    // graph is not saved either.
    bool Lock(const std::filesystem::path& logdir, const std::string& graph) const;

private:
    const ::empiric::inner::log::Logger& logger_;
};

} // namespace empiric::cmd::empiricd::inner::daemon
