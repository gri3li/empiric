// The messages of FUSE, as the scope FUSE of the log, by the levels of -v.
#pragma once

#include <cstdarg>

#include "cmd/empiricd/inner/files/fuse_api.h"

namespace empiric::cmd::empiricd::inner::daemon {

class FuseLogRouter {
public:
    // Before fuse_new().
    void Install() const;

private:
    // FUSE may write a line in parts: a part waits for the rest of its line,
    // in its thread. "fuse: ", with which FUSE starts some, is the scope
    // already.
    static void Write(fuse_log_level level, const char* format, va_list arguments);
};

} // namespace empiric::cmd::empiricd::inner::daemon
