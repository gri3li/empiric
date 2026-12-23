#include "cmd/empiric/handlers/mount/inner/status_reader.h"

#include <optional>
#include <stdexcept>
#include <string>
#include <vector>

#include "client/client.h"
#include "log/log.h"

namespace empiric::cmd::empiric::handlers::mount {

inner::process::Status StatusReader::Read(const mounts::Mount& mount) const {
    const std::optional<pid_t> pid = mounts::Daemon(mount.dir);
    std::string listen;
    std::string logdir = mounts::Logdir(mount.graph);
    std::string log;
    if (pid) {
        log = mounts::Stderr(*pid);
        try {
            listen = client::Server(mount.dir);
            logdir = client::Logdir(mount.dir);
        } catch (const std::runtime_error&) {
            // The server is not told yet, or the mount does not answer: no
            // listen, the logdir of its graph.
            listen.clear();
            logdir = mounts::Logdir(mount.graph);
        }
    } else {
        log::Note(
            mount.dir + ": empiricd is gone\nhint: empiric mount down " + mount.dir + " unmounts it"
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
    const std::optional<mounts::Mount> mount = mounts::Resolve(name);
    if (!mount) {
        throw std::runtime_error(mounts::Path(name) + ": no mount of empiricd");
    }
    return Read(*mount);
}

std::vector<inner::process::Status> StatusReader::ReadAll() const {
    std::vector<inner::process::Status> all;
    for (const mounts::Mount& one : mounts::List()) {
        all.push_back(Read(one));
    }
    return all;
}

std::string StatusReader::Or(const std::string& value) {
    return value.empty() ? "-" : value;
}

} // namespace empiric::cmd::empiric::handlers::mount
