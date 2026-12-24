#include "cmd/empiric/handlers/board/inner/registry.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdlib>
#include <fstream>
#include <iterator>
#include <string>
#include <system_error>

namespace empiric::cmd::empiric::handlers::board {

    std::vector<Board> Registry::List() const {
        std::vector<Board> boards;
        std::error_code error;
        for (const std::filesystem::directory_entry& entry :
             std::filesystem::directory_iterator("/proc", error)) {
            const std::string name = entry.path().filename();
            if (name.empty() || !std::all_of(name.begin(), name.end(), ::isdigit)) {
                continue;
            }
            if (const std::optional<Board> board = BoardOf(std::stoi(name))) {
                boards.push_back(*board);
            }
        }
        std::sort(boards.begin(), boards.end(), [](const Board& a, const Board& b) {
            return a.pid < b.pid;
        });

        return boards;
    }

    std::optional<std::vector<std::string>> Registry::Arguments(pid_t pid) {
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

    bool Registry::Zombie(pid_t pid) {
        std::ifstream in("/proc/" + std::to_string(pid) + "/stat");
        std::string text;
        std::getline(in, text);
        const size_t paren = text.rfind(')');

        return paren == std::string::npos || paren + 2 >= text.size() || text[paren + 2] == 'Z';
    }

    std::filesystem::path Registry::WorkingDirectory(pid_t pid) {
        std::error_code error;

        return std::filesystem::read_symlink("/proc/" + std::to_string(pid) + "/cwd", error);
    }

    std::optional<Board> Registry::BoardOf(pid_t pid) {
        const std::optional<std::vector<std::string>> args = Arguments(pid);
        if (!args || args->empty() || Zombie(pid)) {
            return std::nullopt;
        }
        size_t first = 0;
        while (first < args->size() && first < 2 &&
               std::filesystem::path((*args)[first]).filename() != "tensorboard") {
            ++first;
        }
        if (first == args->size() || first == 2) {
            return std::nullopt;
        }
        Board board{.pid = pid, .logdir = "", .port = Board::kPort, .host = ""};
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
                std::filesystem::path path(*logdir);
                if (path.is_relative()) {
                    path = WorkingDirectory(pid) / path;
                }
                path = path.lexically_normal();
                board.logdir = (path.has_filename() ? path : path.parent_path()).string();
            } else if (const auto port = value(i, "--port")) {
                std::from_chars(port->data(), port->data() + port->size(), board.port);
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

}
