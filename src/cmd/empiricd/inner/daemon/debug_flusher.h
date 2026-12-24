// Writes to disk what the debug ops of the runs on the server wrote to the
// logdir, each second and at its end, so that TensorBoard sees each run soon:
// the writer of TensorFlow keeps it in a buffer until a flush, which the debug
// ops do not do, or until the process ends. A thread of its own, with the
// signals blocked: they go to the loop of FUSE.
//
// The set of files of the server is tfdbg_events.<seconds>.<host>. Two
// empiricd of a graph whose first --debug runs are in one second give it the
// same name, and the second writes over the first.
#pragma once

#include <condition_variable>
#include <mutex>
#include <string>
#include <thread>

namespace empiric::cmd::empiricd::inner::daemon {

    class DebugFlusher {
      public:
        explicit DebugFlusher(std::string logdir);
        ~DebugFlusher();

        DebugFlusher(const DebugFlusher&) = delete;
        DebugFlusher& operator=(const DebugFlusher&) = delete;

      private:
        void Flush() const;

        const std::string logdir_;
        std::mutex mutex_;
        std::condition_variable stop_;
        bool stopped_ = false;
        std::thread thread_;
    };

}
