#include "cmd/empiric/components/node_run_signal_watcher.h"

#include <pthread.h>
#include <thread>

namespace empiric {
namespace {

// The signals that end a run.
sigset_t EndSignals() {
    sigset_t set;
    sigemptyset(&set);
    sigaddset(&set, SIGINT);
    sigaddset(&set, SIGTERM);
    sigaddset(&set, SIGHUP);
    return set;
}

} // namespace

void NodeRunSignalWatcher::Block() const {
    const sigset_t set = EndSignals();
    pthread_sigmask(SIG_BLOCK, &set, nullptr);
}

void NodeRunSignalWatcher::Watch(const std::shared_ptr<NodeRunSession::Handle>& session) const {
    std::thread([weak = std::weak_ptr<NodeRunSession::Handle>(session)] {
        const sigset_t set = EndSignals();
        int signal = 0;
        if (sigwait(&set, &signal) != 0) {
            return;
        }
        std::signal(SIGINT, SIG_DFL);
        std::signal(SIGTERM, SIG_DFL);
        std::signal(SIGHUP, SIG_DFL);
        pthread_sigmask(SIG_UNBLOCK, &set, nullptr);
        if (const std::shared_ptr<NodeRunSession::Handle> open = weak.lock()) {
            open->CloseAnd([signal] { std::raise(signal); });
        }
        std::raise(signal);
    }).detach();
}

} // namespace empiric
