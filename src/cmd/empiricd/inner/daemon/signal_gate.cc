#include "cmd/empiricd/inner/daemon/signal_gate.h"

#include <pthread.h>

namespace empiric::cmd::empiricd::inner::daemon {

    void SignalGate::Block() const {
        const sigset_t ending = Ending();
        pthread_sigmask(SIG_BLOCK, &ending, nullptr);
    }

    void SignalGate::Unblock() const {
        const sigset_t ending = Ending();
        pthread_sigmask(SIG_UNBLOCK, &ending, nullptr);
    }

    sigset_t SignalGate::Ending() {
        sigset_t signals;
        sigemptyset(&signals);
        sigaddset(&signals, SIGINT);
        sigaddset(&signals, SIGTERM);
        sigaddset(&signals, SIGHUP);

        return signals;
    }

}
