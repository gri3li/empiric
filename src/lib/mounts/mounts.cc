#include "mounts/mounts.h"

#include <algorithm>
#include <cctype>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string_view>
#include <system_error>
#include <unistd.h>

namespace empiric::mounts {
namespace {

namespace fs = std::filesystem;

// A field of /proc/self/mounts: a space, a tab, a newline and "\" are in
// octal there, "\040".
std::string Unescape(const std::string& field) {
    std::string text;
    for (size_t i = 0; i < field.size(); ++i) {
        if (field[i] == '\\' && i + 3 < field.size() && std::isdigit(field[i + 1]) &&
            std::isdigit(field[i + 2]) && std::isdigit(field[i + 3])) {
            text += static_cast<char>(
                (field[i + 1] - '0') * 64 + (field[i + 2] - '0') * 8 + (field[i + 3] - '0')
            );
            i += 3;
        } else {
            text += field[i];
        }
    }
    return text;
}

// The text of a file of /proc; "" if it cannot be read, as of a process of
// another user.
std::string ReadProc(const fs::path& path) {
    const std::ifstream in(path);
    std::stringstream text;
    text << in.rdbuf();
    return text.str();
}

// Whether the process is a zombie: it exited, and its parent did not wait
// for it yet. The state is the field after the name, which ends with ")".
bool IsZombie(const fs::path& process) {
    const std::string stat = ReadProc(process / "stat");
    const size_t end = stat.rfind(')');
    return end != std::string::npos && end + 2 < stat.size() && stat[end + 2] == 'Z';
}

// A path without "." and "..", nor "/" at the end: "/tmp/vfs/" is "/tmp/vfs".
fs::path Normal(const fs::path& path) {
    fs::path normal = path.lexically_normal();
    if (!normal.has_filename() && normal.has_relative_path()) {
        normal = normal.parent_path();
    }
    return normal;
}

// The program of /proc/<pid>/exe, without the " (deleted)" that the kernel
// adds when its file is gone, as after a rebuild of empiricd, which replaces
// it while the process runs on.
fs::path Program(const fs::path& exe) {
    constexpr std::string_view kDeleted = " (deleted)";
    const std::string text = exe.string();
    return text.ends_with(kDeleted) ? fs::path(text.substr(0, text.size() - kDeleted.size())) : exe;
}

} // namespace

const char kType[] = "fuse.empiricd";

std::vector<Mount> List() {
    std::vector<Mount> mounts;
    std::istringstream lines(ReadProc("/proc/self/mounts"));
    std::string line;
    while (std::getline(lines, line)) {
        std::istringstream fields(line);
        std::string source, target, type;
        if (fields >> source >> target >> type && type == kType) {
            mounts.push_back({Unescape(source), Unescape(target)});
        }
    }
    return mounts;
}

std::optional<Mount> Find(const std::string& dir) {
    for (const Mount& mount : List()) {
        if (mount.dir == dir) {
            return mount;
        }
    }
    return std::nullopt;
}

std::optional<Mount> Resolve(const std::string& name) {
    const std::string path = Path(name);
    for (const Mount& mount : List()) {
        if (mount.dir == path) {
            return mount;
        }
    }
    // A graph as empiricd names it, mounts::Path() of its file.
    for (const Mount& mount : List()) {
        if (mount.graph == path) {
            return mount;
        }
    }
    return std::nullopt;
}

std::string MountedAlready(const Mount& mount) {
    return mount.graph + " is mounted at " + mount.dir +
        " already: two empiricd would overwrite each other's saves\nhint: use " + mount.dir +
        ", stop it with empiric mount down " + mount.dir + ", or mount a copy of the graph";
}

std::string Logdir(const std::string& graph) {
    return Normal(fs::absolute(graph)).replace_extension(".events").string();
}

std::string Logs(const std::string& graph) {
    return Normal(fs::absolute(graph)).replace_extension(".logs").string();
}

std::vector<Holder> Holders(const std::string& dir) {
    // In `dir`: it, or under it.
    const auto in = [&dir](const fs::path& path) {
        const std::string text = path.string();
        return text == dir || (text.starts_with(dir) && text[dir.size()] == '/');
    };
    std::vector<Holder> holders;
    std::error_code error;
    const std::string self = std::to_string(getpid());
    for (const fs::directory_entry& entry : fs::directory_iterator("/proc", error)) {
        const std::string name = entry.path().filename();
        if (name.empty() || name.find_first_not_of("0123456789") != std::string::npos ||
            name == self) {
            continue;
        }
        std::string what;
        const fs::path cwd = fs::read_symlink(entry.path() / "cwd", error);
        if (!error && in(cwd)) {
            what = "its current directory is " + cwd.string();
        }
        error.clear();
        for (const fs::directory_entry& fd : fs::directory_iterator(entry.path() / "fd", error)) {
            if (!what.empty()) {
                break;
            }
            const fs::path file = fs::read_symlink(fd.path(), error);
            if (!error && in(file)) {
                what = "has " + file.string() + " open";
            }
            error.clear();
        }
        error.clear();
        if (what.empty()) {
            continue;
        }
        std::string comm = ReadProc(entry.path() / "comm");
        if (!comm.empty() && comm.back() == '\n') {
            comm.pop_back();
        }
        holders.push_back({static_cast<pid_t>(std::stol(name)), comm, what});
    }
    std::sort(holders.begin(), holders.end(), [](const Holder& a, const Holder& b) {
        return a.pid < b.pid;
    });
    return holders;
}

std::optional<pid_t> Daemon(const std::string& dir) {
    std::error_code error;
    for (const fs::directory_entry& entry : fs::directory_iterator("/proc", error)) {
        const std::string name = entry.path().filename();
        if (name.empty() || name.find_first_not_of("0123456789") != std::string::npos) {
            continue;
        }
        const fs::path exe = Program(fs::read_symlink(entry.path() / "exe", error));
        if (error || exe.filename() != "empiricd" || IsZombie(entry.path())) {
            error.clear();
            continue;
        }
        const fs::path cwd = fs::read_symlink(entry.path() / "cwd", error);
        if (error) {
            error.clear();
            continue;
        }
        // The arguments, after the command: any of them may be the target,
        // as the options of empiricd go before or after it.
        std::istringstream arguments(ReadProc(entry.path() / "cmdline"));
        std::string argument;
        std::getline(arguments, argument, '\0');
        while (std::getline(arguments, argument, '\0')) {
            if (Normal(cwd / argument) == Normal(dir)) {
                return static_cast<pid_t>(std::stol(name));
            }
        }
    }
    return std::nullopt;
}

std::string Path(const std::string& dir) {
    std::error_code error;
    // Symbolic links resolved, as the kernel resolves them for the table; a
    // mount whose empiricd died cannot be looked into, so its path stays as
    // given.
    const fs::path canonical = fs::canonical(dir, error);
    return error ? Normal(fs::absolute(dir)).string() : canonical.string();
}

std::string Stderr(pid_t pid) {
    std::error_code error;
    const fs::path file = fs::read_symlink("/proc/" + std::to_string(pid) + "/fd/2", error);
    return error ? "" : file.string();
}

std::string EscapeOption(const std::string& value) {
    std::string text;
    for (const char c : value) {
        if (c == ',' || c == '\\') {
            text += '\\';
        }
        text += c;
    }
    return text;
}

} // namespace empiric::mounts
