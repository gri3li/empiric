// The signals that end empiricd: SIGINT, SIGTERM and SIGHUP. main() blocks
// them first, so every thread it starts, those of the server among them, keeps
// them blocked; FuseServer lets them come to its thread only once the handlers
// of FUSE are set. One that comes while empiricd starts waits for them, so it
// never kills empiricd with a mount left behind.
#pragma once

#include <csignal>

namespace empiric::cmd::empiricd::inner::daemon {

class SignalGate {
public:
    // Blocks them in this thread and the threads it makes after.
    void Block() const;

    // Lets them come to this thread.
    void Unblock() const;

private:
    static sigset_t Ending();
};

} // namespace empiric::cmd::empiricd::inner::daemon
