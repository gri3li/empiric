#include "cmd/empiricd/inner/daemon/debug_flusher.h"

#include <chrono>
#include <csignal>
#include <pthread.h>
#include <utility>

#include "tensorflow/core/util/debug_events_writer.h"

namespace empiric::cmd::empiricd::inner::daemon {

    DebugFlusher::DebugFlusher(std::string logdir)
        : logdir_(std::move(logdir)) {
        sigset_t all;
        sigset_t old;
        sigfillset(&all);
        pthread_sigmask(SIG_BLOCK, &all, &old);
        thread_ = std::thread([this] {
            std::unique_lock lock(mutex_);
            while (!stop_.wait_for(lock, std::chrono::seconds(1), [this] { return stopped_; })) {
                Flush();
            }
        });
        pthread_sigmask(SIG_SETMASK, &old, nullptr);
    }

    DebugFlusher::~DebugFlusher() {
        {
            const std::lock_guard lock(mutex_);
            stopped_ = true;
        }
        stop_.notify_one();
        thread_.join();
        Flush();
    }

    void DebugFlusher::Flush() const {
        // None until the first debug op of a run on this server.
        tensorflow::tfdbg::DebugEventsWriter* writer = nullptr;
        if (tensorflow::tfdbg::DebugEventsWriter::LookUpDebugEventsWriter(logdir_, &writer).ok()) {
            writer->FlushExecutionFiles().IgnoreError();
            writer->FlushNonExecutionFiles().IgnoreError();
        }
    }

}
