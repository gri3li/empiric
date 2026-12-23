#include "inner/definition/input.h"

namespace empiric::inner::definition {

std::string Input::Node(const std::string& input) {
    const size_t begin = input.starts_with('^') ? 1 : 0;
    const size_t colon = input.find(':', begin);
    return input.substr(begin, colon == std::string::npos ? colon : colon - begin);
}

bool Input::IsArgument(const std::string& input) {
    return !input.empty() && !input.starts_with('^') && input.find(':') == std::string::npos;
}

} // namespace empiric::inner::definition
