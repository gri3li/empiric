// The error of a resource that does not have an action.

#pragma once

#include <stdexcept>

namespace empiric::cmd::empiricd::inner::resources {

// Such as destroying a VariableV2.
struct Refused : std::runtime_error {
    using std::runtime_error::runtime_error;
};

} // namespace empiric::cmd::empiricd::inner::resources
