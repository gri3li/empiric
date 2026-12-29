#include <algorithm>
#include <arpa/inet.h>
#include <cstdlib>
#include <fcntl.h>
#include <fstream>
#include <iterator>
#include <netinet/in.h>
#include <sstream>
#include <stdexcept>
#include <sys/socket.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>

#include "cmd/empiricd/handlers/create.h"
#include "cmd/empiricd/handlers/flush.h"
#include "cmd/empiricd/handlers/getattr.h"
#include "cmd/empiricd/handlers/mkdir.h"
#include "cmd/empiricd/handlers/open.h"
#include "cmd/empiricd/handlers/read.h"
#include "cmd/empiricd/handlers/readdir.h"
#include "cmd/empiricd/handlers/release.h"
#include "cmd/empiricd/handlers/rename.h"
#include "cmd/empiricd/handlers/unlink.h"
#include "cmd/empiricd/handlers/utimens.h"
#include "cmd/empiricd/handlers/write.h"
#include "cmd/empiricd/inner/daemon/listen_binder.h"
#include "cmd/empiricd/inner/daemon/tf_server.h"
#include "cmd/empiricd/unit_mount.h"

// In place of the one of libfuse, which knows only the threads of its loop.
extern "C" fuse_context* fuse_get_context() {
    static thread_local fuse_context context;
    context.private_data = empiric::cmd::empiricd::UnitMount::current();

    return &context;
}

namespace empiric::cmd::empiricd {

    static std::string Read(const std::filesystem::path& path) {
        std::ifstream in(path, std::ios::binary);

        return {std::istreambuf_iterator<char>(in), {}};
    }

    class UnitMount::Capture {
      public:
        explicit Capture(const std::filesystem::path& file)
            : stderr_(dup(STDERR_FILENO)) {
            const int fd = open(file.c_str(), O_WRONLY | O_CREAT | O_APPEND | O_CLOEXEC, 0600);
            dup2(fd, STDERR_FILENO);
            close(fd);
        }

        ~Capture() {
            dup2(stderr_, STDERR_FILENO);
            close(stderr_);
        }

        Capture(const Capture&) = delete;
        Capture& operator=(const Capture&) = delete;

      private:
        const int stderr_;
    };

    Container* UnitMount::current_ = nullptr;

    const std::string& UnitMount::Server() {
        static const std::string server = [] {
            const int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
            sockaddr_in address{};
            address.sin_family = AF_INET;
            address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // and a free port
            socklen_t size = sizeof(address);
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the API of sockets
            auto* const any = reinterpret_cast<sockaddr*>(&address);
            const bool found = bind(fd, any, size) == 0 && getsockname(fd, any, &size) == 0;
            close(fd);
            if (!found) {
                throw std::runtime_error("no port for a server");
            }
            const std::string at = inner::daemon::ListenBinder().At(
                "127.0.0.1:" + std::to_string(ntohs(address.sin_port))
            );
            inner::daemon::TfServer().Start(at);

            return "grpc://" + at;
        }();

        return server;
    }

    void UnitMount::Clean(const std::string& path) {
        std::istringstream names(Names(path));
        for (std::string name; names >> name;) {
            const std::string child = std::string(path).append("/").append(name);
            if (S_ISDIR(Stat(child).st_mode)) {
                Clean(child);
            } else {
                Remove(child);
            }
        }
    }

    UnitMount::UnitMount(
        const std::string& text,
        const std::string& name,
        const std::string& server
    ) {
        std::string dir = (std::filesystem::temp_directory_path() / "unit.XXXXXX").string();
        if (!mkdtemp(dir.data())) {
            throw std::runtime_error("no directory for a mount");
        }
        dir_ = dir;
        path_ = (dir_ / name).string();
        PutFile(text);
        logger_.Setup("EMPIRICD", 2, ::empiric::inner::log::Logger::Format::kDaemon);
        try {
            container_ = std::make_unique<Container>(
                path_,
                inner::files::Info{
                    .server = server,
                    .logdir = (dir_ / "graph.events").string(),
                    .op_libraries = {},
                },
                logger_
            );
        } catch (...) {
            std::filesystem::remove_all(dir_);
            throw;
        }
        capture_ = std::make_unique<Capture>(dir_ / "log");
        current_ = container_.get();
    }

    UnitMount::~UnitMount() {
        current_ = nullptr;
        container_.reset();
        capture_.reset();
        std::error_code error;
        std::filesystem::remove_all(dir_, error);
    }

    std::string UnitMount::Data(const std::string& name) {
        return Read(std::filesystem::path("tests/data") / name);
    }

    int UnitMount::Close(const std::string& path, fuse_file_info& info) {
        const int result = handlers::Flush(path.c_str(), &info);
        handlers::Release(path.c_str(), &info);

        return -result;
    }

    int UnitMount::Put(const std::string& path, const std::string& text) {
        fuse_file_info info{};
        info.flags = O_WRONLY | O_TRUNC;
        const int opened = Has(path) ? handlers::Open(path.c_str(), &info)
                                     : handlers::Create(path.c_str(), 0644, &info);
        if (opened != 0) {
            return -opened;
        }
        // In two pieces, as a long text comes.
        const size_t half = text.size() / 2;
        handlers::Write(path.c_str(), text.data(), half, 0, &info);
        handlers::Write(
            path.c_str(),
            text.data() + half,
            text.size() - half,
            static_cast<off_t>(half),
            &info
        );

        return Close(path, info);
    }

    int UnitMount::Append(const std::string& path, const std::string& text) {
        fuse_file_info info{};
        info.flags = O_WRONLY;
        if (const int opened = handlers::Open(path.c_str(), &info); opened != 0) {
            return -opened;
        }
        const off_t end = Stat(path).st_size;
        handlers::Write(path.c_str(), text.data(), text.size(), end, &info);

        return Close(path, info);
    }

    std::string UnitMount::Get(const std::string& path) {
        fuse_file_info info{};
        info.flags = O_RDONLY;
        if (handlers::Open(path.c_str(), &info) != 0) {
            return "none";
        }
        std::string text;
        char piece[100];
        while (const int n = handlers::Read(
                   path.c_str(),
                   piece,
                   sizeof piece,
                   static_cast<off_t>(text.size()),
                   &info
               )) {
            text.append(piece, static_cast<size_t>(n));
        }
        handlers::Release(path.c_str(), &info);

        return text;
    }

    std::string UnitMount::Names(const std::string& path) {
        std::vector<std::string> names;
        const auto fill =
            [](void* to, const char* name, const struct stat*, off_t, fuse_fill_dir_flags) {
                static_cast<std::vector<std::string>*>(to)->emplace_back(name);

                return 0;
            };
        if (handlers::ReadDir(path.c_str(), &names, fill, 0, nullptr, fuse_readdir_flags{}) != 0) {
            return "none";
        }
        std::sort(names.begin(), names.end());
        std::string text;
        for (const std::string& name : names) {
            if (name != "." && name != "..") {
                text += (text.empty() ? "" : " ") + name;
            }
        }

        return text;
    }

    bool UnitMount::Has(const std::string& path) {
        struct stat st{};

        return handlers::GetAttr(path.c_str(), &st, nullptr) == 0;
    }

    struct stat UnitMount::Stat(const std::string& path) {
        struct stat st{};
        handlers::GetAttr(path.c_str(), &st, nullptr);

        return st;
    }

    int64_t UnitMount::Time(const std::string& path) {
        const timespec time = Stat(path).st_mtim;

        return static_cast<int64_t>(time.tv_sec) * 1'000'000'000 + time.tv_nsec;
    }

    int UnitMount::Move(const std::string& from, const std::string& to, unsigned int flags) {
        return -handlers::Rename(from.c_str(), to.c_str(), flags);
    }

    int UnitMount::Remove(const std::string& path) {
        return -handlers::Unlink(path.c_str());
    }

    int UnitMount::MakeDir(const std::string& path) {
        return -handlers::MkDir(path.c_str(), 0755);
    }

    int UnitMount::RemoveDir(const std::string& path) {
        return -handlers::RmDir(path.c_str());
    }

    int UnitMount::Touch(const std::string& path, int64_t seconds) {
        const timespec times[2] = {{seconds, 0}, {seconds, 0}};

        return -handlers::UTimeNs(path.c_str(), times, nullptr);
    }

    std::string UnitMount::File() const {
        return Read(path_);
    }

    void UnitMount::PutFile(const std::string& text) const {
        std::ofstream(path_, std::ios::binary) << text;
    }

    std::string UnitMount::Log() const {
        return Read(dir_ / "log");
    }

}
