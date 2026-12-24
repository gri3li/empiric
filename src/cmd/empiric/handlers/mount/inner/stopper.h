// A mount brought down, as empiric mount down does: its empiricd stopped and
// waited for, or, when that died, the directory unmounted; each told of,
// "empiricd 42 stopped", "unmounted /mnt/g".

#pragma once

#include <chrono>
#include <string>
#include <vector>

#include "inner/mounts/process_reader.h"
#include "inner/mounts/registry.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::mount {

    class Stopper {
      public:
        // What it takes must outlive it.
        Stopper(
            const ::empiric::inner::text::Colorizer& colorizer,
            const ::empiric::inner::mounts::Registry& mounts,
            const ::empiric::inner::mounts::ProcessReader& processes
        )
            : colorizer_(colorizer)
            , mounts_(mounts)
            , processes_(processes) {}

        // Stops the mount that `name` names, its target or its source, and prints
        // what was done to stdout. A busy one is stopped only when `lazy`, as
        // umount --lazy does. Throws std::runtime_error when there is none, it is
        // busy, empiricd does not end in time, or it cannot be unmounted.
        void Stop(const std::string& name, bool lazy) const;

      private:
        // How long empiricd has to end after SIGTERM.
        static constexpr std::chrono::seconds kWait{10};

        // The error of a busy mount: who holds it, and how to free it.
        static std::string Busy(
            const std::string& dir,
            const std::vector<::empiric::inner::mounts::Holder>& holders
        );

        // Unmounts `dir` with fusermount3 -u, as a user may, not only root; with -z
        // if `lazy`.
        static void Unmount(const std::string& dir, bool lazy);

        const ::empiric::inner::text::Colorizer& colorizer_;
        const ::empiric::inner::mounts::Registry& mounts_;
        const ::empiric::inner::mounts::ProcessReader& processes_;
    };

}
