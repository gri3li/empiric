// The signals that end a run: Ctrl+C, kill, the close of a terminal. The
// server keeps the session of a client that is gone, so on one of them the
// session is closed first.

#pragma once

#include <csignal>
#include <memory>

#include "cmd/empiric/handlers/node/inner/run_session.h"

namespace empiric::cmd::empiric::handlers::node {

    class RunSignalWatcher {
      public:
        // Blocks the signals, in this thread and the threads it makes after, such
        // as those of TensorFlow: they wait for Watch(). A signal ignored by the
        // parent, as SIGINT of a job in the background, stays ignored.
        void Block() const;

        // On a signal of Block(), closes the session and ends the process with
        // that signal, as it would have ended without this. A second signal ends
        // it at once, if closing waits for a server that does not answer. The
        // watcher does not own the session: the run closes it at its end, as
        // without signals.
        void Watch(const std::shared_ptr<RunSession::Handle>& session) const;

      private:
        // The signals that end a run.
        static sigset_t EndSignals();
    };

}
