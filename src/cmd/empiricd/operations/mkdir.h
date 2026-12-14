// The operations mkdir and rmdir of FUSE: a scope, kept by a NoOp <scope>/.keep.

#pragma once

#include <cerrno>
#include <optional>
#include <string>
#include <sys/stat.h>

#include "../mount.h"

namespace empiric {

namespace detail {

// The scope of the graph at `path`; none, with the error in `code`, for
// another place.
inline std::optional<std::string> Scope(const char* path, int& code) {
    const std::optional<layout::Location> location = layout::Parse(path);
    if (location && InFunctions(*location)) {
        code = -EROFS;
        return std::nullopt;
    }
    if (!location || location->kind != layout::Kind::kScope || location->name.empty()) {
        code = -EPERM;
        return std::nullopt;
    }
    return location->name;
}

} // namespace detail

inline int MkDir(const char* path, mode_t) {
    int code = 0;
    const std::optional<std::string> scope = detail::Scope(path, code);
    return scope ? Change("mkdir", path, [&] { GetMount().definition.MakeScope(*scope); }) : code;
}

// ENOTEMPTY for a scope with nodes but its .keep.
inline int RmDir(const char* path) {
    int code = 0;
    const std::optional<std::string> scope = detail::Scope(path, code);
    return scope ? Change("rmdir", path, [&] { GetMount().definition.RemoveScope(*scope); }) : code;
}

} // namespace empiric
