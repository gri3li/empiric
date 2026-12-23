#include "inner/version/formatter.h"

#include <string>

#include "tensorflow/c/c_api.h"

// The Makefile defines it for this file only, from the file VERSION, so a new
// version rebuilds it alone. clangd, which has only compile_flags.txt, sees
// this one.
#ifndef EMPIRIC_VERSION
#define EMPIRIC_VERSION "unknown"
#endif

namespace empiric::inner::version {

std::string Formatter::Format() const {
    return std::string("tensorflow ") + TF_Version() + "\nempiric " EMPIRIC_VERSION;
}

} // namespace empiric::inner::version
