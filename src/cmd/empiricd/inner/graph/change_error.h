// A refused change of the definition.

#pragma once

#include <stdexcept>
#include <string>

namespace empiric::cmd::empiricd::inner::graph {

// With the errno for the file system: ENOENT, EEXIST, EBUSY, ENOTEMPTY, EINVAL
// (TensorFlow refused it), EROFS (read-only), EIO (no save).
struct ChangeError : std::runtime_error {
    ChangeError(int code, const std::string& message)
        : std::runtime_error(message)
        , code(code) {}

    int code;
};

} // namespace empiric::cmd::empiricd::inner::graph
