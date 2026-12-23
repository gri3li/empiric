// Writes a node file of a mount.

#pragma once

#include <filesystem>
#include <string>

namespace empiric::cmd::empiric::inner::client {

class Writer {
public:
    // Writes `text` to the node file `path`, as cp does, and tells of an error
    // of close(), where empiricd refuses a change: a new file when `create`,
    // which must not exist, else one that exists, replaced. Throws
    // std::runtime_error that names the file and the errno.
    void Write(const std::filesystem::path& path, const std::string& text, bool create) const;
};

} // namespace empiric::cmd::empiric::inner::client
