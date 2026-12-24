// The statuses of the mounts of empiricd, read from /proc and the files of
// each mount. A mount whose empiricd is gone is dead, with no process, nor
// server, and a note on stderr says how to unmount it.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/process/status.h"
#include "inner/log/logger.h"
#include "inner/mounts/mount.h"
#include "inner/mounts/process_reader.h"
#include "inner/mounts/registry.h"

namespace empiric::cmd::empiric::handlers::mount {

    class StatusReader {
      public:
        // What it takes must outlive it.
        StatusReader(
            const inner::client::Reader& mount_reader,
            const ::empiric::inner::log::Logger& logger,
            const ::empiric::inner::mounts::Registry& mounts,
            const ::empiric::inner::mounts::ProcessReader& processes
        )
            : mount_reader_(mount_reader)
            , logger_(logger)
            , mounts_(mounts)
            , processes_(processes) {}

        inner::process::Status Read(const ::empiric::inner::mounts::Mount& mount) const;

        // The status of the mount that `name` names, its target or its source.
        // Throws std::runtime_error when there is none.
        inner::process::Status Read(const std::string& name) const;

        // All the mounts of this machine.
        std::vector<inner::process::Status> ReadAll() const;

      private:
        static std::string Or(const std::string& value);
        const inner::client::Reader& mount_reader_;
        const ::empiric::inner::log::Logger& logger_;
        const ::empiric::inner::mounts::Registry& mounts_;
        const ::empiric::inner::mounts::ProcessReader& processes_;
    };

}
