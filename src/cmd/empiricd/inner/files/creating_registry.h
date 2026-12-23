// The files being made: one made by create() is there for its opener until
// release().

#pragma once

#include <cstddef>
#include <map>
#include <mutex>
#include <optional>
#include <string>

#include "cmd/empiricd/inner/files/handle.h"

namespace empiric::cmd::empiricd::inner::files {

class CreatingRegistry {
public:
    void Add(const std::string& path, const Handle* handle);
    void Remove(const std::string& path);
    // The size of a file being made; none if `path` is no such file.
    std::optional<size_t> Size(const std::string& path) const;

private:
    mutable std::mutex mutex_;
    std::map<std::string, const Handle*> creating_;
};

} // namespace empiric::cmd::empiricd::inner::files
