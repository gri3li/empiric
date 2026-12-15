#include "version/version.h"

#include <string>

#include "tensorflow/c/c_api.h"

// The Makefile defines it for this file only, from the file VERSION. clangd,
// which has only compile_flags.txt, sees this one.
#ifndef EMPIRIC_VERSION
#define EMPIRIC_VERSION "unknown"
#endif

namespace empiric::version {

std::string Empiric() {
    return EMPIRIC_VERSION;
}

std::string Text() {
    return std::string("tensorflow ") + TF_Version() + "\nempiric " + Empiric();
}

} // namespace empiric::version
