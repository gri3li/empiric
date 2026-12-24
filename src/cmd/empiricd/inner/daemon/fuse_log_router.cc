#include "cmd/empiricd/inner/daemon/fuse_log_router.h"

#include <cstdio>
#include <string>
#include <utility>

namespace empiric::cmd::empiricd::inner::daemon {

    void FuseLogRouter::Install() const {
        target_ = &logger_;
        fuse_set_log_func(Write);
    }

    void FuseLogRouter::Write(fuse_log_level level, const char* format, va_list arguments) {
        thread_local std::string line;
        va_list copy;
        va_copy(copy, arguments);
        const int size = std::vsnprintf(nullptr, 0, format, copy);
        va_end(copy);
        if (size <= 0) {
            return;
        }
        std::string part(static_cast<std::size_t>(size) + 1, '\0');
        std::vsnprintf(part.data(), part.size(), format, arguments);
        part.resize(static_cast<std::size_t>(size));
        line += part;
        if (!line.ends_with('\n')) {
            return;
        }
        std::string message = std::move(line);
        line.clear();
        if (message.starts_with("fuse: ")) {
            message.erase(0, 6);
        }
        using Level = ::empiric::inner::log::Logger::Level;
        const Level ours = level <= FUSE_LOG_ERR ? Level::kError
            : level <= FUSE_LOG_NOTICE           ? Level::kWarning
            : level == FUSE_LOG_INFO             ? Level::kInfo
                                                 : Level::kDebug;
        target_->Write(::empiric::inner::log::Logger::Scope::kFuse, ours, message);
    }

}
