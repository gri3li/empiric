// Which version of a file is on the disk, to tell that another program wrote it
// or put another file in its place. There is no lock that would stop one: those
// of Linux hold only for programs that ask for them.

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <sys/stat.h>

namespace empiric::inner::source {

    struct Stamp {
        // Of the file at `path`; none if there is none.
        static std::optional<Stamp> Of(const std::string& path);
        // Of an open file. It keeps it when it is renamed.
        static std::optional<Stamp> Of(int fd);

        static Stamp Of(const struct stat& st);

        bool operator==(const Stamp&) const = default;

        uint64_t inode;
        int64_t size;
        int64_t mtime; // in nanoseconds since the epoch
    };

}
