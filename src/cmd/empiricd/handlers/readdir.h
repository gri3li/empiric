// The operation readdir of FUSE: the names in a directory.

#pragma once

#include <cerrno>
#include <optional>
#include <string>
#include <sys/stat.h>

#include "cmd/empiricd/container.h"

namespace empiric::cmd::empiricd::handlers {

    inline int ReadDir(
        const char* path,
        void* buffer,
        fuse_fill_dir_t fill,
        off_t,
        fuse_file_info*,
        fuse_readdir_flags
    ) {
        const std::optional<inner::files::Entry> dir = Container::Current().reader().Find(
            path,
            true
        );
        if (!dir || !S_ISDIR(dir->mode)) {
            return -ENOENT;
        }
        fill(buffer, ".", nullptr, 0, fuse_fill_dir_flags{});
        fill(buffer, "..", nullptr, 0, fuse_fill_dir_flags{});
        for (const std::string& name : dir->names) {
            fill(buffer, name.c_str(), nullptr, 0, fuse_fill_dir_flags{});
        }

        return 0;
    }

}
