#include "status.h"

#include <algorithm>
#include <cstdio>
#include <optional>
#include <stdexcept>

#include "client/client.h"
#include "log/log.h"
#include "style/style.h"

namespace empiric::status {
namespace {

std::string Or(const std::string& value) {
    return value.empty() ? "-" : value;
}

// The values of `fields` of `one`, apart by a tab.
std::string Line(const Status& one, const std::vector<std::string>& fields) {
    std::string line;
    for (const std::string& field : fields) {
        const std::vector<std::string>& all = Fields(one.kind);
        const size_t at = std::find(all.begin(), all.end(), field) - all.begin();
        line += (line.empty() ? "" : "\t") + one.values[at];
    }
    return line;
}

// The width of the names of a block: the longest, samples, and a space.
constexpr size_t kNameWidth = 8;

// A line of a block, "state   up": the label as is, the value painted, the
// state as a state, green when up and red when dead, - faint. Values are data:
// -o prints them, never painted (Line).
std::string BlockLine(const std::string& name, const std::string& value) {
    style::Role role = style::Role::kValue;
    if (value == "-") {
        role = style::Role::kNone;
    } else if (name == "state") {
        role = value == "up" ? style::Role::kGood : style::Role::kBad;
    }
    return style::Label(name, kNameWidth) + style::Paint(style::Stream::kOut, role, value);
}

} // namespace

const std::vector<std::string>& Fields(Kind kind) {
    static const std::vector<std::string> mount =
        {"state", "pid", "listen", "graph", "mount", "logdir", "log"};
    static const std::vector<std::string> board = [] {
        std::vector<std::string> fields = mount;
        fields.insert(fields.end(), {"samples", "purge", "reload", "title"});
        return fields;
    }();
    return kind == Kind::kMount ? mount : board;
}

Selection AddField(CLI::App* command, Kind kind) {
    const std::vector<std::string>& all = Fields(kind);
    auto fields = std::make_shared<std::vector<std::string>>();
    std::string names;
    for (const std::string& field : all) {
        names += (names.empty() ? "" : ", ") + field;
    }
    command
        ->add_option(
            "-o,--field",
            *fields,
            "Print only the values of these fields, a line per object: " + names
        )
        ->type_name("<field>")
        // One value an -o, so that the next argument is not a field; all of
        // them kept, a,b as a and b.
        ->allow_extra_args(false)
        ->delimiter(',')
        ->check(CLI::IsMember(all).description(""));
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
        const std::vector<std::string>& names = Fields(all[i].kind);
        for (size_t f = 0; f < names.size(); ++f) {
            std::printf("%s\n", BlockLine(names[f], all[i].values[f]).c_str());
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
        log::Note(
            mount.dir + ": empiricd is gone\nhint: empiric mount down " + mount.dir + " unmounts it"
        );
    }
    return {
        .kind = Kind::kMount,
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
        .kind = Kind::kBoard,
        .values = {
            "up",
            std::to_string(board.pid),
            boards::Listen(board),
            Or(graph),
            Or(mount),
            Or(board.logdir),
            Or(mounts::Stderr(board.pid)),
            Or(board.samples),
            Or(board.purge),
            Or(board.reload),
            Or(board.title)
        },
    };
}

} // namespace empiric::status
