#include "inner/log/tensorflow_sink.h"

#include <string_view>

#include "absl/base/log_severity.h"
#include "absl/log/globals.h"
#include "absl/log/internal/globals.h"
#include "absl/log/log_sink_registry.h"

namespace empiric::inner::log {

    TensorFlowSink::~TensorFlowSink() {
        if (attached_) {
            absl::RemoveLogSink(this);
        }
    }

    void TensorFlowSink::Attach() {
        // TensorFlow logs through absl, which read TF_CPP_MIN_LOG_LEVEL when the
        // library was loaded: its level is set here, on absl itself. What passes
        // goes to our sink alone: the sink of absl to stderr takes nothing once
        // absl is initialized (absl::InitializeLog(), which TensorFlow does not
        // export, is this and a time zone that is not used here).
        absl::SetMinLogLevel(
            logger_.Shown(Logger::Level::kInfo)          ? absl::LogSeverityAtLeast::kInfo
                : logger_.Shown(Logger::Level::kWarning) ? absl::LogSeverityAtLeast::kWarning
                                                         : absl::LogSeverityAtLeast::kError
        );
        absl::SetGlobalVLogLevel(logger_.Shown(Logger::Level::kDebug) ? 1 : 0);
        absl::SetStderrThreshold(absl::LogSeverityAtLeast::kInfinity);
        absl::log_internal::SetInitialized();
        absl::AddLogSink(this);
        attached_ = true;
    }

    void TensorFlowSink::Send(const absl::LogEntry& entry) {
        // gRPC is built into TensorFlow from its own sources.
        const Logger::Scope scope = entry.source_filename().starts_with("external/grpc/")
            ? Logger::Scope::kGrpc
            : Logger::Scope::kTensorFlow;
        Logger::Level level = Logger::Level::kInfo;
        switch (entry.log_severity()) {
            case absl::LogSeverity::kFatal:
                level = Logger::Level::kFatal;
                break;
            case absl::LogSeverity::kError:
                level = Logger::Level::kError;
                break;
            case absl::LogSeverity::kWarning:
                level = Logger::Level::kWarning;
                break;
            case absl::LogSeverity::kInfo:
                // VLOG(n) comes as INFO with a verbosity.
                level = entry.verbosity() >= 0 ? Logger::Level::kDebug : Logger::Level::kInfo;
                break;
        }
        logger_.Write(
            scope,
            level,
            std::string_view(entry.text_message().data(), entry.text_message().size())
        );
    }

}
