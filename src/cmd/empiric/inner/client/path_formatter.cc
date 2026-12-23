#include "cmd/empiric/inner/client/path_formatter.h"

namespace empiric::cmd::empiric::inner::client {

std::string PathFormatter::Format(const std::filesystem::path& path, bool relative) const {
    return relative ? path.lexically_relative(std::filesystem::current_path()).string()
                    : path.string();
}

} // namespace empiric::cmd::empiric::inner::client
