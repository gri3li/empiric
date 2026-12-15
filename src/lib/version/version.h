// The versions for --version of empiric and empiricd.

#pragma once

#include <string>

namespace empiric::version {

// The version of empiric, from the file VERSION: "0.1.0".
std::string Empiric();

// Lines for --version, TensorFlow first, as loaded now:
//
//   tensorflow 2.22.0
//   empiric 0.1.0
std::string Text();

} // namespace empiric::version
