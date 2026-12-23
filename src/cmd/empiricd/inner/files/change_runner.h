// A change of the definition or the resources, as an operation of FUSE answers
// it.

#pragma once

#include <functional>
#include <string>

namespace empiric::cmd::empiricd::inner::files {

class ChangeRunner {
public:
    // Runs `change`. Returns 0, or -errno and logs why.
    int
    Run(const std::string& what,
        const std::string& path,
        const std::function<void()>& change) const;
};

} // namespace empiric::cmd::empiricd::inner::files
