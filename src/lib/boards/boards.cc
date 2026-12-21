#include "boards/boards.h"

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <optional>
#include <stdexcept>
#include <system_error>

#include "mounts/mounts.h"

namespace empiric::boards {
namespace {

namespace fs = std::filesystem;

// The arguments of a process, from /proc/<pid>/cmdline; none if it is gone.
std::optional<std::vector<std::string>> Arguments(pid_t pid) {
    std::ifstream in("/proc/" + std::to_string(pid) + "/cmdline", std::ios::binary);
    if (!in) {
        return std::nullopt;
    }
    // A process that ends while it is read fails the read with ESRCH, which
    // libstdc++ throws from the stream buffer: it is gone, as if never seen.
    std::string text;
    try {
        text.assign(std::istreambuf_iterator<char>(in), {});
    } catch (const std::ios_base::failure&) {
        return std::nullopt;
    }
    std::vector<std::string> args;
    size_t start = 0;
    while (start < text.size()) {
        const size_t end = text.find('\0', start);
        args.push_back(text.substr(start, end - start));
        start = end == std::string::npos ? text.size() : end + 1;
    }
    return args;
}

// Whether `pid` is a zombie: it ended, and nothing has waited for it.
bool Zombie(pid_t pid) {
    std::ifstream in("/proc/" + std::to_string(pid) + "/stat");
    std::string text;
    std::getline(in, text);
    const size_t paren = text.rfind(')');
    return paren == std::string::npos || paren + 2 >= text.size() || text[paren + 2] == 'Z';
}

// The working directory of `pid`, for a relative --logdir.
fs::path WorkingDirectory(pid_t pid) {
    std::error_code error;
    return fs::read_symlink("/proc/" + std::to_string(pid) + "/cwd", error);
}

// The board of a process, if it is tensorboard: its program, or its first
// argument after python, is named so.
std::optional<Board> BoardOf(pid_t pid) {
    const std::optional<std::vector<std::string>> args = Arguments(pid);
    if (!args || args->empty() || Zombie(pid)) {
        return std::nullopt;
    }
    size_t first = 0;
    while (first < args->size() && first < 2 &&
           fs::path((*args)[first]).filename() != "tensorboard") {
        ++first;
    }
    if (first == args->size() || first == 2) {
        return std::nullopt;
    }
    Board board{.pid = pid, .logdir = "", .port = kPort, .host = ""};
    // --name value or --name=value.
    const auto value = [&](size_t& i, const std::string& name) -> std::optional<std::string> {
        const std::string& arg = (*args)[i];
        if (arg == name && i + 1 < args->size()) {
            return (*args)[++i];
        }
        if (arg.starts_with(name + "=")) {
            return arg.substr(name.size() + 1);
        }
        return std::nullopt;
    };
    for (size_t i = first + 1; i < args->size(); ++i) {
        if (const auto logdir = value(i, "--logdir")) {
            fs::path path(*logdir);
            if (path.is_relative()) {
                path = WorkingDirectory(pid) / path;
            }
            path = path.lexically_normal();
            board.logdir = (path.has_filename() ? path : path.parent_path()).string();
        } else if (const auto port = value(i, "--port")) {
            board.port = std::atoi(port->c_str());
        } else if (const auto host = value(i, "--host")) {
            board.host = *host;
        } else if ((*args)[i] == "--bind_all") {
            board.host = "0.0.0.0";
        } else if (const auto samples = value(i, "--samples_per_plugin")) {
            board.samples = *samples;
        } else if (const auto purge = value(i, "--purge_orphaned_data")) {
            board.purge = *purge;
        } else if (const auto reload = value(i, "--reload_interval")) {
            board.reload = *reload;
        } else if (const auto title = value(i, "--window_title")) {
            board.title = *title;
        }
    }
    return board;
}

} // namespace

std::vector<Board> List() {
    std::vector<Board> boards;
    std::error_code error;
    for (const fs::directory_entry& entry : fs::directory_iterator("/proc", error)) {
        const std::string name = entry.path().filename();
        if (name.empty() || !std::all_of(name.begin(), name.end(), ::isdigit)) {
            continue;
        }
        if (const std::optional<Board> board = BoardOf(std::atoi(name.c_str()))) {
            boards.push_back(*board);
        }
    }
    std::sort(boards.begin(), boards.end(), [](const Board& a, const Board& b) {
        return a.pid < b.pid;
    });
    return boards;
}

std::string Listen(const Board& board) {
    std::string host = board.host.empty() ? "localhost" : board.host;
    if (host.find(':') != std::string::npos) {
        host = "[" + host + "]";
    }
    return "http://" + host + ":" + std::to_string(board.port);
}

std::string GraphOfLogdir(const std::string& logdir) {
    for (const mounts::Mount& mount : mounts::List()) {
        if (mounts::Logdir(mount.graph) == logdir) {
            return mount.graph;
        }
    }
    std::vector<std::string> graphs;
    std::error_code error;
    for (const fs::directory_entry& entry :
         fs::directory_iterator(fs::path(logdir).parent_path(), error)) {
        if (entry.is_regular_file(error) && mounts::Logdir(entry.path()) == logdir) {
            graphs.push_back(entry.path().string());
        }
    }
    std::sort(graphs.begin(), graphs.end());
    return graphs.empty() ? "" : graphs.front();
}

std::string GraphOf(const std::string& name) {
    if (const std::optional<mounts::Mount> mount = mounts::Resolve(name)) {
        return mount->graph;
    }
    std::error_code error;
    if (fs::is_directory(name, error)) {
        throw std::runtime_error(
            mounts::Path(name) +
            ": no mount of empiricd; name its graph, as the logdir is next to it"
        );
    }
    return mounts::Path(name);
}

std::string LogdirOf(const std::string& name) {
    return mounts::Logdir(GraphOf(name));
}

std::string NoBoard(const std::string& name) {
    return mounts::Path(name) + ": no board of tensorboard";
}

} // namespace empiric::boards
