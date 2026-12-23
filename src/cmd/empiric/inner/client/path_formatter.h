// A path to print.

#pragma once

#include <filesystem>
#include <string>

namespace empiric::cmd::empiric::inner::client {

class PathFormatter {
public:
    // As the user gave it: relative to the current directory when `relative`,
    // else as `path` is, absolute.
    std::string Format(const std::filesystem::path& path, bool relative) const;
};

} // namespace empiric::cmd::empiric::inner::client
