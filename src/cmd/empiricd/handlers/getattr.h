// The operation getattr of FUSE: the type, the rights, the size and the times
// of an entry.

#pragma once

#include <cerrno>
#include <cstdint>
#include <ctime>
#include <optional>
#include <sys/stat.h>

#include "cmd/empiricd/container.h"
#include "inner/definition/times.h"

namespace empiric::cmd::empiricd::handlers {

    // Nanoseconds since the epoch as a timespec.
    inline timespec TimeSpec(int64_t time) {
        return {
            static_cast<time_t>(time / 1'000'000'000),
            static_cast<long>(time % 1'000'000'000),
        };
    }

    inline int GetAttr(const char* path, struct stat* st, fuse_file_info*) {
        Container& container = Container::Current();
        *st = {};
        st->st_nlink = 1;
        const std::optional<inner::files::Entry> entry = container.reader().Find(path);
        if (!entry) {
            // A file being made is there for its opener until it is closed.
            const std::optional<size_t> size = container.creating().Size(path);
            if (!size) {
                return -ENOENT;
            }
            st->st_mode = S_IFREG | 0644;
            st->st_size = static_cast<off_t>(*size);
            st->st_mtim = st->st_ctim = st->st_atim = TimeSpec(
                ::empiric::inner::definition::Times::Now()
            );

            return 0;
        }
        st->st_mode = entry->mode;
        st->st_nlink = S_ISDIR(entry->mode) ? 2 : 1;
        st->st_size = static_cast<off_t>(entry->content.size());
        // No access times are kept: one is the time of the last change.
        st->st_mtim = st->st_atim = TimeSpec(entry->mtime);
        st->st_ctim = TimeSpec(entry->ctime);

        return 0;
    }

}
