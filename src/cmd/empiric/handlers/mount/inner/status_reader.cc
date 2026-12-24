#include "cmd/empiric/handlers/mount/inner/status_reader.h"

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "inner/mounts/mount.h"

namespace empiric::cmd::empiric::handlers::mount {

    inner::process::Status StatusReader::Read(const ::empiric::inner::mounts::Mount& mount) const {
        const std::optional<pid_t> pid = processes_.Daemon(mount.dir);
        std::string listen;
        std::string logdir = ::empiric::inner::mounts::Mount::Logdir(mount.graph);
        std::string log;
        if (pid) {
            log = processes_.Stderr(*pid);
            try {
                listen = mount_reader_.Server(mount.dir);
                logdir = mount_reader_.Logdir(mount.dir);
            } catch (const std::runtime_error&) {
                // The server is not told yet, or the mount does not answer: no
                // listen, the logdir of its graph.
                listen.clear();
                logdir = ::empiric::inner::mounts::Mount::Logdir(mount.graph);
            }
        } else {
            logger_.Note(
                mount.dir + ": empiricd is gone\nhint: empiric mount down " + mount.dir +
                " unmounts it"
            );
        }

        return {
            .kind = inner::process::Status::Kind::kMount,
            .values = {
                pid ? "up" : "dead",
                pid ? std::to_string(*pid) : "-",
                Or(listen),
                Or(mount.graph),
                Or(mount.dir),
                Or(logdir),
                Or(log)
            },
        };
    }

    inner::process::Status StatusReader::Read(const std::string& name) const {
        const std::optional<::empiric::inner::mounts::Mount> mount = mounts_.Resolve(name);
        if (!mount) {
            throw std::runtime_error(
                ::empiric::inner::mounts::Mount::Path(name) + ": no mount of empiricd"
            );
        }

        return Read(*mount);
    }

    std::vector<inner::process::Status> StatusReader::ReadAll() const {
        std::vector<inner::process::Status> all;
        for (const ::empiric::inner::mounts::Mount& one : mounts_.List()) {
            all.push_back(Read(one));
        }

        return all;
    }

    std::string StatusReader::Or(const std::string& value) {
        return value.empty() ? "-" : value;
    }

}
