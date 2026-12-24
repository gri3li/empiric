#include "inner/mounts/process_reader.h"

#include <algorithm>
#include <fstream>
#include <sstream>
#include <string_view>
#include <system_error>
#include <unistd.h>

#include "inner/mounts/mount.h"

namespace empiric::inner::mounts {

    std::vector<Holder> ProcessReader::Holders(const std::string& dir) const {
        // In `dir`: it, or under it.
        const auto in = [&dir](const std::filesystem::path& path) {
            const std::string text = path.string();

            return text == dir || (text.starts_with(dir) && text[dir.size()] == '/');
        };
        std::vector<Holder> holders;
        std::error_code error;
        const std::string self = std::to_string(getpid());
        for (const std::filesystem::directory_entry& entry :
             std::filesystem::directory_iterator("/proc", error)) {
            const std::string name = entry.path().filename();
            if (name.empty() || name.find_first_not_of("0123456789") != std::string::npos ||
                name == self) {
                continue;
            }
            std::string what;
            const std::filesystem::path cwd = std::filesystem::read_symlink(
                entry.path() / "cwd",
                error
            );
            if (!error && in(cwd)) {
                what = "its current directory is " + cwd.string();
            }
            error.clear();
            for (const std::filesystem::directory_entry& fd :
                 std::filesystem::directory_iterator(entry.path() / "fd", error)) {
                if (!what.empty()) {
                    break;
                }
                const std::filesystem::path file = std::filesystem::read_symlink(fd.path(), error);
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

    std::optional<pid_t> ProcessReader::Daemon(const std::string& dir) const {
        std::error_code error;
        for (const std::filesystem::directory_entry& entry :
             std::filesystem::directory_iterator("/proc", error)) {
            const std::string name = entry.path().filename();
            if (name.empty() || name.find_first_not_of("0123456789") != std::string::npos) {
                continue;
            }
            const std::filesystem::path exe = Program(
                std::filesystem::read_symlink(entry.path() / "exe", error)
            );
            if (error || exe.filename() != "empiricd" || IsZombie(entry.path())) {
                error.clear();
                continue;
            }
            const std::filesystem::path cwd = std::filesystem::read_symlink(
                entry.path() / "cwd",
                error
            );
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
                if (Mount::Normal(cwd / argument) == Mount::Normal(dir)) {
                    return static_cast<pid_t>(std::stol(name));
                }
            }
        }

        return std::nullopt;
    }

    std::string ProcessReader::Stderr(pid_t pid) const {
        std::error_code error;
        const std::filesystem::path file = std::filesystem::read_symlink(
            "/proc/" + std::to_string(pid) + "/fd/2",
            error
        );

        return error ? "" : file.string();
    }

    std::string ProcessReader::ReadProc(const std::filesystem::path& path) {
        const std::ifstream in(path);
        std::stringstream text;
        text << in.rdbuf();

        return text.str();
    }

    bool ProcessReader::IsZombie(const std::filesystem::path& process) {
        const std::string stat = ReadProc(process / "stat");
        const size_t end = stat.rfind(')');

        return end != std::string::npos && end + 2 < stat.size() && stat[end + 2] == 'Z';
    }

    std::filesystem::path ProcessReader::Program(const std::filesystem::path& exe) {
        constexpr std::string_view kDeleted = " (deleted)";
        const std::string text = exe.string();

        return text.ends_with(kDeleted)
            ? std::filesystem::path(text.substr(0, text.size() - kDeleted.size()))
            : exe;
    }

}
