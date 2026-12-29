#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <fstream>
#include <iostream>
#include <iterator>
#include <ranges>
#include <stdexcept>
#include <sys/stat.h>
#include <unistd.h>

#include "cmd/empiric/router.h"
#include "cmd/empiric/unit_client.h"

namespace empiric::cmd::empiric {

    static std::string Read(const std::filesystem::path& path) {
        std::ifstream in(path, std::ios::binary);

        return {std::istreambuf_iterator<char>(in), {}};
    }

    // Sends a stream of the process to `file` while it lives.
    class Redirect {
      public:
        Redirect(int stream, const std::filesystem::path& file)
            : stream_(stream)
            , kept_(dup(stream)) {
            // What doctest has printed so far is not of the command.
            std::cout.flush();
            std::fflush(nullptr);
            const int fd = open(file.c_str(), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
            dup2(fd, stream_);
            close(fd);
        }

        ~Redirect() {
            std::cout.flush();
            std::fflush(nullptr);
            dup2(kept_, stream_);
            close(kept_);
        }

        Redirect(const Redirect&) = delete;
        Redirect& operator=(const Redirect&) = delete;

      private:
        const int stream_;
        const int kept_;
    };

    // The working directory while it lives.
    class Directory {
      public:
        explicit Directory(const std::filesystem::path& path)
            : kept_(std::filesystem::current_path()) {
            std::filesystem::current_path(path);
        }

        ~Directory() {
            std::error_code error;
            std::filesystem::current_path(kept_, error);
        }

        Directory(const Directory&) = delete;
        Directory& operator=(const Directory&) = delete;

      private:
        const std::filesystem::path kept_;
    };

    UnitClient::UnitClient(const std::string& text, const std::string& server)
        : mount_(text, "graph.pbtxt", server) {
        std::string dir = (std::filesystem::temp_directory_path() / "client.XXXXXX").string();
        if (!mkdtemp(dir.data())) {
            throw std::runtime_error("no directory for a client");
        }
        root_ = std::filesystem::path(dir) / "graph";
    }

    UnitClient::~UnitClient() {
        std::error_code error;
        std::filesystem::remove_all(root_.parent_path(), error);
    }

    UnitClient::Result UnitClient::Run(
        const std::vector<std::string>& args,
        const std::string& dir
    ) {
        Files before;
        ReadMount("/nodes", before);
        ReadMount("/library", before);
        WriteDisk(before);
        std::vector<const char*> argv = {"empiric"};
        for (const std::string& arg : args) {
            argv.push_back(arg.c_str());
        }
        const std::filesystem::path out = root_.parent_path() / "out";
        const std::filesystem::path err = root_.parent_path() / "err";
        Result result{};
        {
            const Directory there(root_ / dir);
            const Redirect to_out(STDOUT_FILENO, out);
            const Redirect to_err(STDERR_FILENO, err);
            result.code = Router().Run(static_cast<int>(argv.size()), argv.data());
        }
        result.out = Read(out);
        result.err = Read(err);
        Follow(before, ReadDisk());

        return result;
    }

    void UnitClient::ReadMount(const std::string& path, Files& files) {
        files[path + "/"] = "";
        std::vector<std::string> names;
        for (const auto part : std::views::split(mount_.Names(path), ' ')) {
            if (!part.empty()) {
                names.emplace_back(part.begin(), part.end());
            }
        }
        for (const std::string& name : names) {
            const std::string child = std::string(path).append("/").append(name);
            if (S_ISDIR(mount_.Stat(child).st_mode)) {
                ReadMount(child, files);
            } else {
                files[child] = mount_.Get(child);
            }
        }
    }

    UnitClient::Files UnitClient::ReadDisk() const {
        Files files;
        for (const std::string area : {"nodes", "library"}) {
            files["/" + area + "/"] = "";
            for (const auto& entry : std::filesystem::recursive_directory_iterator(root_ / area)) {
                const std::string path = "/" + entry.path().lexically_relative(root_).string();
                if (entry.is_directory()) {
                    files[path + "/"] = "";
                } else {
                    files[path] = Read(entry.path());
                }
            }
        }

        return files;
    }

    void UnitClient::WriteDisk(const Files& files) {
        std::filesystem::remove_all(root_);
        std::filesystem::create_directories(root_ / ".empiric");
        for (const auto& [path, text] : files) {
            const std::filesystem::path file = root_ / path.substr(1);
            if (path.ends_with('/')) {
                std::filesystem::create_directories(file);
            } else {
                std::filesystem::create_directories(file.parent_path());
                std::ofstream(file, std::ios::binary) << text;
            }
        }
        for (const std::string name : {"graph.pb", "server", "logdir"}) {
            std::ofstream(root_ / ".empiric" / name, std::ios::binary)
                << mount_.Get("/.empiric/" + name);
        }
    }

    void UnitClient::Follow(const Files& before, const Files& after) {
        const auto done = [](int code, const std::string& path) {
            if (code != 0) {
                throw std::runtime_error("the mount refuses " + path);
            }
        };
        const auto dir = [](const std::string& path) {
            return path.substr(0, path.size() - 1);
        };
        for (const auto& [path, text] : after) { // the outer ones first
            if (path.ends_with('/') && !before.contains(path)) {
                done(mount_.MakeDir(dir(path)), path);
            }
        }
        for (const auto& [path, text] : before) {
            if (!path.ends_with('/') && !after.contains(path)) {
                done(mount_.Remove(path), path);
            }
        }
        for (const auto& [path, text] : after) {
            const auto old = before.find(path);
            if (!path.ends_with('/') && (old == before.end() || old->second != text)) {
                done(mount_.Put(path, text), path);
            }
        }
        for (const auto& [path, text] : std::views::reverse(before)) { // the inner ones first
            if (path.ends_with('/') && !after.contains(path)) {
                done(mount_.RemoveDir(dir(path)), path);
            }
        }
    }

}
