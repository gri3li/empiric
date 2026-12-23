// A node file of a mount.

#pragma once

#include <filesystem>

#include "inner/layout/location.h"

namespace empiric::cmd::empiric::inner::client {

// The root of the mount, and where in it the node is.
struct NodeFile {
    std::filesystem::path root;
    ::empiric::inner::layout::Location location;
};

} // namespace empiric::cmd::empiric::inner::client
