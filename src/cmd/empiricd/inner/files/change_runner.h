// A change of the definition or the resources, as an operation of FUSE answers
// it.

#pragma once

#include <functional>
#include <string>

#include "inner/log/logger.h"

namespace empiric::cmd::empiricd::inner::files {

    class ChangeRunner {
      public:
        // `logger` must outlive it.
        explicit ChangeRunner(const ::empiric::inner::log::Logger& logger)
            : logger_(logger) {}

        // Runs `change`. Returns 0, or -errno and logs why.
        int Run(
            const std::string& what,
            const std::string& path,
            const std::function<void()>& change
        ) const;

      private:
        const ::empiric::inner::log::Logger& logger_;
    };

}
