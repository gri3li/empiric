#include "log/log.h"

#include <cstdio>
#include <string>

#include "absl/base/log_severity.h"
#include "absl/log/globals.h"

namespace empiric::log {
namespace {

std::string program = "empiric";
int verbosity = 0;

void Print(const std::string& prefix, const std::string& message) {
    std::fprintf(stderr, "%s: %s%s\n", program.c_str(), prefix.c_str(), message.c_str());
}

} // namespace

void Setup(const std::string& name, int level) {
    program = name;
    verbosity = level;
    // TensorFlow logs through absl, which read TF_CPP_MIN_LOG_LEVEL when the
    // library was loaded: its level is set here, on absl itself.
    const absl::LogSeverityAtLeast tensorflow = level >= kDebug ? absl::LogSeverityAtLeast::kInfo
        : level >= kTensorFlow                                  ? absl::LogSeverityAtLeast::kWarning
        : level >= kDone                                        ? absl::LogSeverityAtLeast::kError
                                                                : absl::LogSeverityAtLeast::kFatal;
    absl::SetMinLogLevel(tensorflow);
    absl::SetStderrThreshold(tensorflow);
}

bool Enabled(int level) {
    return verbosity >= level;
}

void Error(const std::string& message) {
    Print("", message);
}

void Warning(const std::string& message) {
    Print("warning: ", message);
}

void Info(int level, const std::string& message) {
    if (Enabled(level)) {
        Print("", message);
    }
}

} // namespace empiric::log
