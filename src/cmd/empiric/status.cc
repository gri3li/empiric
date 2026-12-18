#include "status.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <stdexcept>

#include "client/client.h"

namespace empiric::status {
namespace {

std::string Or(const std::string& value) {
    return value.empty() ? "-" : value;
}

} // namespace

const std::vector<std::string> kFields = {"state", "pid", "listen", "graph", "logdir", "log"};

Selection AddField(CLI::App* command) {
    auto fields = std::make_shared<std::vector<std::string>>();
    std::string names;
    for (const std::string& field : kFields) {
        names += (names.empty() ? "" : ", ") + field;
    }
    command
        ->add_option(
            "-o,--field",
            *fields,
            "print only the values of these fields, a line per object: " + names
        )
        ->type_name("<field>")
        // One value an -o, so that the next argument is not a field; all of
        // them kept, a,b as a and b.
        ->allow_extra_args(false)
        ->delimiter(',')
        ->check(CLI::IsMember(kFields).description(""));
    return fields;
}

void Print(const std::vector<Status>& all, const std::vector<std::string>& fields) {
    for (size_t i = 0; i < all.size(); ++i) {
        const Status& one = all[i];
        if (!fields.empty()) {
            std::string line;
            for (const std::string& field : fields) {
                const size_t at =
                    std::find(kFields.begin(), kFields.end(), field) - kFields.begin();
                line += (line.empty() ? "" : "\t") + one.values[at];
            }
            std::printf("%s\n", line.c_str());
            continue;
        }
        std::printf("%s%s\n", i > 0 ? "\n" : "", one.name.c_str());
        for (size_t f = 0; f < kFields.size(); ++f) {
            std::printf("  %-7s %s\n", kFields[f].c_str(), one.values[f].c_str());
        }
    }
}

Status Of(const mounts::Mount& mount) {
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
        std::fprintf(
            stderr,
            "%s: empiricd is gone; empiric mount down %s unmounts it\n",
            mount.dir.c_str(),
            mount.dir.c_str()
        );
    }
    return {
        .name = mount.dir,
        .values = {
            pid ? "up" : "dead",
            pid ? std::to_string(*pid) : "-",
            Or(listen),
            Or(mount.graph),
            Or(logdir),
            Or(log)
        },
    };
}

Status Of(const boards::Board& board) {
    return {
        .name = boards::Url(board),
        .values = {
            "up",
            std::to_string(board.pid),
            boards::Listen(board),
            Or(board.logdir.empty() ? "" : boards::GraphOfLogdir(board.logdir)),
            Or(board.logdir),
            Or(mounts::Stderr(board.pid))
        },
    };
}

} // namespace empiric::status
