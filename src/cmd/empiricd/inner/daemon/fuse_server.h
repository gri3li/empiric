// The mount of FUSE and its loop, from the mount to the unmount.
#pragma once

#include <string>

#include "cmd/empiricd/inner/daemon/signal_gate.h"
#include "cmd/empiricd/inner/files/fuse_api.h"
#include "cmd/empiricd/inner/files/info.h"
#include "inner/log/logger.h"

namespace empiric::cmd::empiricd::inner::daemon {

    class FuseServer {
      public:
        // What it takes must outlive it.
        FuseServer(const SignalGate& gate, const ::empiric::inner::log::Logger& logger)
            : gate_(gate)
            , logger_(logger) {}

        // Mounts at `mountpoint` with `operations`, which get `data` as their
        // private_data, for the graph of the file `graph`, and serves until the
        // unmount or a signal; with -vvv FUSE logs every request. `info` is for
        // the log. Returns the exit code.
        int Serve(
            const fuse_operations& operations,
            void* data,
            const std::string& graph,
            const files::Info& info,
            const std::string& mountpoint
        ) const;

      private:
        // The value of a FUSE option, as -o takes it: "," and "\" escaped with "\".
        static std::string EscapeOption(const std::string& value);

        const SignalGate& gate_;
        const ::empiric::inner::log::Logger& logger_;
    };

}
