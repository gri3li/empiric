#include "inner/source/stamp.h"

namespace empiric::inner::source {

    Stamp Stamp::Of(const struct stat& st) {
        return {
            .inode = st.st_ino,
            .size = st.st_size,
            .mtime = static_cast<int64_t>(st.st_mtim.tv_sec) * 1'000'000'000 + st.st_mtim.tv_nsec,
        };
    }

    std::optional<Stamp> Stamp::Of(const std::string& path) {
        struct stat st{};
        if (::stat(path.c_str(), &st) != 0) {
            return std::nullopt;
        }

        return Of(st);
    }

    std::optional<Stamp> Stamp::Of(int fd) {
        struct stat st{};
        if (::fstat(fd, &st) != 0) {
            return std::nullopt;
        }

        return Of(st);
    }

}
