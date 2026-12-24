#include "inner/endpoint/endpoint.h"

#include <arpa/inet.h>
#include <cerrno>
#include <charconv>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <netinet/in.h>
#include <set>
#include <sstream>
#include <stdexcept>
#include <sys/socket.h>
#include <system_error>
#include <unistd.h>
#include <vector>

namespace empiric::inner::endpoint {

    Endpoint Endpoint::Parse(const std::string& text, const Endpoint& defaults) {
        Endpoint endpoint = defaults;
        std::string host;
        std::string port;
        bool has_port = false;
        if (text.starts_with('[')) {
            const size_t close = text.find(']');
            if (close == std::string::npos) {
                throw std::invalid_argument(text + ": not [<host>]:<port>");
            }
            host = text.substr(1, close - 1);
            if (close + 1 < text.size()) {
                if (text[close + 1] != ':') {
                    throw std::invalid_argument(text + ": not [<host>]:<port>");
                }
                port = text.substr(close + 2);
                has_port = true;
            }
            if (!IsV6(host)) {
                throw std::invalid_argument(text + ": the host is not an address of IPv6");
            }
        } else {
            const size_t colon = text.find(':');
            if (colon != std::string::npos && text.find(':', colon + 1) != std::string::npos) {
                throw std::invalid_argument(
                    text + ": an address of IPv6 goes in brackets, [::1]:1561"
                );
            }
            host = text.substr(0, colon);
            if (colon != std::string::npos) {
                port = text.substr(colon + 1);
                has_port = true;
            }
            if (!host.empty() && !IsV4(host)) {
                const bool digits = host.find_first_not_of("0123456789") == std::string::npos;
                throw std::invalid_argument(
                    text + ": the host is not an address of IPv4 or IPv6" +
                    (digits ? "; a port alone is :" + host : "")
                );
            }
        }
        if (!host.empty()) {
            endpoint.host = host;
        }
        if (has_port) {
            endpoint.port = PortOf(text, port);
        }

        return endpoint;
    }

    std::string Endpoint::Text() const {
        const std::string address = IsV6(host) ? "[" + host + "]" : host;

        return address + ":" + std::to_string(port);
    }

    bool Endpoint::Free() const {
        const bool v6 = IsV6(host);
        const int fd = socket(v6 ? AF_INET6 : AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
        if (fd < 0) {
            return false;
        }
        const int on = 1;
        setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on));
        int result = -1;
        if (v6) {
            sockaddr_in6 address{};
            address.sin6_family = AF_INET6;
            address.sin6_port = htons(static_cast<uint16_t>(port));
            inet_pton(AF_INET6, host.c_str(), &address.sin6_addr);
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the API of sockets
            result = bind(fd, reinterpret_cast<const sockaddr*>(&address), sizeof(address));
        } else {
            sockaddr_in address{};
            address.sin_family = AF_INET;
            address.sin_port = htons(static_cast<uint16_t>(port));
            inet_pton(AF_INET, host.c_str(), &address.sin_addr);
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the API of sockets
            result = bind(fd, reinterpret_cast<const sockaddr*>(&address), sizeof(address));
        }
        const int failure = errno;
        close(fd);

        // Only EADDRINUSE: an address not of this machine is for the server to
        // tell, as it does.
        return result == 0 || failure != EADDRINUSE;
    }

    std::optional<int> Endpoint::NextFree() const {
        for (int next = port + 1; next <= port + kTries && next <= 65535; ++next) {
            if (Endpoint{.host = host, .port = next}.Free()) {
                return next;
            }
        }

        return std::nullopt;
    }

    std::optional<std::string> Endpoint::Holder() const {
        std::set<std::string> inodes = Listening("/proc/net/tcp", port);
        inodes.merge(Listening("/proc/net/tcp6", port));
        if (inodes.empty()) {
            return std::nullopt;
        }
        std::error_code error;
        for (const std::filesystem::directory_entry& process :
             std::filesystem::directory_iterator("/proc", error)) {
            const std::string pid = process.path().filename();
            if (pid.find_first_not_of("0123456789") != std::string::npos) {
                continue;
            }
            std::error_code denied;
            for (const std::filesystem::directory_entry& fd :
                 std::filesystem::directory_iterator(process.path() / "fd", denied)) {
                const std::string target =
                    std::filesystem::read_symlink(fd.path(), denied).string();
                // socket:[12345]
                if (target.starts_with("socket:[") &&
                    inodes.contains(target.substr(8, target.size() - 9))) {
                    return NameOf(process.path()) + " " + pid;
                }
            }
        }

        return std::nullopt;
    }

    std::string Endpoint::InUse() const {
        std::string text = Text() + " is in use";
        if (const std::optional<std::string> holder = Holder()) {
            text += " by " + *holder;
        }
        if (const std::optional<int> next = NextFree()) {
            text += "\nhint: --listen " + Endpoint{.host = host, .port = *next}.Text() + " is free";
        }

        return text;
    }

    bool Endpoint::Answers() const {
        Endpoint to = *this;
        if (to.host == "0.0.0.0") {
            to.host = "127.0.0.1";
        } else if (to.host == "::") {
            to.host = "::1";
        }
        const bool v6 = to.host.find(':') != std::string::npos;
        const int fd = socket(v6 ? AF_INET6 : AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
        if (fd < 0) {
            return false;
        }
        int result = -1;
        if (v6) {
            sockaddr_in6 address{};
            address.sin6_family = AF_INET6;
            address.sin6_port = htons(static_cast<uint16_t>(to.port));
            inet_pton(AF_INET6, to.host.c_str(), &address.sin6_addr);
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the API of sockets
            result = connect(fd, reinterpret_cast<const sockaddr*>(&address), sizeof(address));
        } else {
            sockaddr_in address{};
            address.sin_family = AF_INET;
            address.sin_port = htons(static_cast<uint16_t>(to.port));
            inet_pton(AF_INET, to.host.c_str(), &address.sin_addr);
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the API of sockets
            result = connect(fd, reinterpret_cast<const sockaddr*>(&address), sizeof(address));
        }
        close(fd);

        return result == 0;
    }

    bool Endpoint::IsV4(const std::string& host) {
        in_addr address{};

        return inet_pton(AF_INET, host.c_str(), &address) == 1;
    }

    bool Endpoint::IsV6(const std::string& host) {
        in6_addr address{};

        return inet_pton(AF_INET6, host.c_str(), &address) == 1;
    }

    int Endpoint::PortOf(const std::string& text, const std::string& port) {
        int value = 0;
        const char* end = port.data() + port.size();
        const auto [rest, error] = std::from_chars(port.data(), end, value);
        if (port.empty() || error != std::errc() || rest != end || value < 1 || value > 65535) {
            throw std::invalid_argument(text + ": the port is not in 1..65535");
        }

        return value;
    }

    std::set<std::string> Endpoint::Listening(const std::string& table, int port) {
        std::set<std::string> inodes;
        std::ifstream in(table);
        std::string line;
        std::getline(in, line); // the header
        while (std::getline(in, line)) {
            std::istringstream fields(line);
            std::string slot, local, remote, state, queues, timer, retransmits, uid, timeout, inode;
            fields >> slot >> local >> remote >> state >> queues >> timer >> retransmits >> uid >>
                timeout >> inode;
            const size_t colon = local.rfind(':');
            if (state != "0A" || colon == std::string::npos) {
                continue;
            }
            if (std::stoi(local.substr(colon + 1), nullptr, 16) == port) {
                inodes.insert(inode);
            }
        }

        return inodes;
    }

    std::string Endpoint::NameOf(const std::filesystem::path& process) {
        std::ifstream in(process / "cmdline", std::ios::binary);
        // A process that ends while it is read fails the read with ESRCH, which
        // libstdc++ throws from the stream buffer: it has no name, as if gone.
        std::string text;
        try {
            text.assign(std::istreambuf_iterator<char>(in), {});
        } catch (const std::ios_base::failure&) {
            text.clear();
        }
        std::vector<std::string> args;
        for (size_t start = 0; start < text.size();) {
            const size_t end = text.find('\0', start);
            args.push_back(text.substr(start, end - start));
            start = end == std::string::npos ? text.size() : end + 1;
        }
        if (args.empty()) {
            return "a process";
        }
        std::string name = std::filesystem::path(args[0]).filename();
        if (name.starts_with("python") && args.size() > 1) {
            name = std::filesystem::path(args[1]).filename();
        }

        return name;
    }

}
