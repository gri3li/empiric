// The messages of FUSE, as the scope FUSE of the log, by the levels of -v.
#pragma once

#include <cstdarg>

#include "cmd/empiricd/inner/files/fuse_api.h"
#include "inner/log/logger.h"

namespace empiric::cmd::empiricd::inner::daemon {

    class FuseLogRouter {
      public:
        // `logger` must outlive it.
        explicit FuseLogRouter(const ::empiric::inner::log::Logger& logger)
            : logger_(logger) {}

        // Before fuse_new(). The logger of the last one installed gets them.
        void Install() const;

      private:
        // FUSE may write a line in parts: a part waits for the rest of its line,
        // in its thread. "fuse: ", with which FUSE starts some, is the scope
        // already.
        static void Write(fuse_log_level level, const char* format, va_list arguments);

        // fuse_set_log_func() takes a bare function, with no data of the caller:
        // the one static pointer of the program to a dependency.
        static inline const ::empiric::inner::log::Logger* target_ = nullptr;
        const ::empiric::inner::log::Logger& logger_;
    };

}
