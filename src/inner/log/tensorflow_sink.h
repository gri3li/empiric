// The logs of TensorFlow, and of gRPC in it, written by a Logger, not by absl
// to stderr.

#pragma once

#include "absl/log/log_entry.h"
#include "absl/log/log_sink.h"
#include "inner/log/logger.h"

namespace empiric::inner::log {

    class TensorFlowSink final : public absl::LogSink {
      public:
        // `logger` must outlive the sink.
        explicit TensorFlowSink(const Logger& logger)
            : logger_(logger) {}

        ~TensorFlowSink() override;

        TensorFlowSink(const TensorFlowSink&) = delete;
        TensorFlowSink& operator=(const TensorFlowSink&) = delete;

        // From now on the logs of TensorFlow and gRPC come here, by the levels of
        // the logger; -vvv turns on VLOG(1) of TensorFlow, as DEBUG. Once a
        // process, after Logger::Setup() and before TensorFlow logs anything.
        void Attach();

        void Send(const absl::LogEntry& entry) override;

      private:
        const Logger& logger_;
        bool attached_ = false;
    };

}
