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

// The values of `fields` of `one`, apart by a tab.
std::string Line(const Status& one, const std::vector<std::string>& fields) {
    std::string line;
    for (const std::string& field : fields) {
        const size_t at = std::find(kFields.begin(), kFields.end(), field) - kFields.begin();
        line += (line.empty() ? "" : "\t") + one.values[at];
    }
    return line;
}

} // namespace

const std::vector<std::string> kFields =
    {"state", "pid", "listen", "graph", "mount", "logdir", "log"};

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
        if (!fields.empty()) {
            std::printf("%s\n", Line(all[i], fields).c_str());
            continue;
        }
        if (i > 0) {
            std::printf("\n");
        }
        for (size_t f = 0; f < kFields.size(); ++f) {
            std::printf("%-7s %s\n", kFields[f].c_str(), all[i].values[f].c_str());
        }
    }
}

void List(const std::vector<Status>& all, const std::vector<std::string>& fields) {
    for (const Status& one : all) {
        std::printf(
            "%s\n",
            Line(one, fields.empty() ? std::vector<std::string>{"graph"} : fields).c_str()
        );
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

Status Of(const boards::Board& board) {
    const std::string graph = board.logdir.empty() ? "" : boards::GraphOfLogdir(board.logdir);
    std::string mount;
    for (const mounts::Mount& one : mounts::List()) {
        if (!graph.empty() && one.graph == graph) {
            mount = one.dir;
        }
    }
    return {
        .values = {
            "up",
            std::to_string(board.pid),
            boards::Listen(board),
            Or(graph),
            Or(mount),
            Or(board.logdir),
            Or(mounts::Stderr(board.pid))
        },
    };
}

} // namespace empiric::status
