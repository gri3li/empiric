#include "cmd/empiricd/inner/daemon/listen.h"

#include <arpa/inet.h>
#include <cerrno>
#include <charconv>
#include <cstring>
#include <dlfcn.h>
#include <netinet/in.h>
#include <stdexcept>
#include <string>
#include <sys/socket.h>
#include <system_error>

namespace empiric::cmd::empiricd::inner::daemon {
namespace {

// What bind() puts in place of "all the interfaces" on the port. Set once by
// At(), before the server starts and makes threads; only read after.
struct Place {
    bool set = false; // false: all the interfaces, as TensorFlow binds them
    int port = 0;
    bool v4 = false; // the host is of IPv4: `ipv4`, and `ipv6` mapped
    in_addr ipv4{};
    in6_addr ipv6{};
};

Place place;

bool IsAny(const in6_addr& address) {
    return std::memcmp(&address, &in6addr_any, sizeof(address)) == 0;
}

} // namespace

std::string At(const std::string& address) {
    std::string host;
    std::string port_text;
    if (address.starts_with('[')) {
        const size_t close = address.find(']');
        if (close == std::string::npos || address.compare(close + 1, 1, ":") != 0) {
            throw std::invalid_argument(address + ": not [<host>]:<port>");
        }
        host = address.substr(1, close - 1);
        port_text = address.substr(close + 2);
    } else {
        const size_t colon = address.rfind(':');
        if (colon == std::string::npos) {
            throw std::invalid_argument(address + ": not <host>:<port>");
        }
        host = address.substr(0, colon);
        if (host.find(':') != std::string::npos) {
            throw std::invalid_argument(
                address + ": an address of IPv6 goes in brackets, [::1]:1561"
            );
        }
        port_text = address.substr(colon + 1);
    }
    int port = 0;
    const char* end = port_text.data() + port_text.size();
    const auto [rest, error] = std::from_chars(port_text.data(), end, port);
    if (port_text.empty() || error != std::errc() || rest != end || port < 1 || port > 65535) {
        throw std::invalid_argument(address + ": the port is not in 1..65535");
    }

    Place next;
    next.port = port;
    std::string grpc;
    if (inet_pton(AF_INET, host.c_str(), &next.ipv4) == 1) {
        next.v4 = true;
        next.set = next.ipv4.s_addr != htonl(INADDR_ANY);
        // ::ffff:a.b.c.d
        next.ipv6.s6_addr[10] = 0xff;
        next.ipv6.s6_addr[11] = 0xff;
        std::memcpy(&next.ipv6.s6_addr[12], &next.ipv4, sizeof(next.ipv4));
        grpc = host;
    } else if (inet_pton(AF_INET6, host.c_str(), &next.ipv6) == 1) {
        next.set = !IsAny(next.ipv6);
        grpc = "[" + host + "]";
    } else {
        throw std::invalid_argument(address + ": the host is not an address of IPv4 or IPv6");
    }
    place = next;
    // All the interfaces: the server reaches itself at the loopback.
    return (next.set ? grpc : "localhost") + ":" + std::to_string(port);
}

} // namespace empiric::cmd::empiricd::inner::daemon

using empiric::cmd::empiricd::inner::daemon::place;

// The bind() of the process, before the one of libc (see listen.h). Any other
// call goes to libc as it is.
// NOLINTNEXTLINE(readability-inconsistent-declaration-parameter-name): libc names them __fd...
extern "C" int bind(int socket, const sockaddr* address, socklen_t length) {
    using Bind = int (*)(int, const sockaddr*, socklen_t);
    // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): dlsym gives a void*
    static const auto libc = reinterpret_cast<Bind>(dlsym(RTLD_NEXT, "bind"));
    if (!libc) {
        errno = ENOSYS;
        return -1;
    }
    if (!place.set || address == nullptr) {
        return libc(socket, address, length);
    }
    if (address->sa_family == AF_INET6 && length >= sizeof(sockaddr_in6)) {
        sockaddr_in6 ipv6{};
        std::memcpy(&ipv6, address, sizeof(ipv6));
        if (ntohs(ipv6.sin6_port) == place.port &&
            std::memcmp(&ipv6.sin6_addr, &in6addr_any, sizeof(in6_addr)) == 0) {
            ipv6.sin6_addr = place.ipv6;
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the API of sockets
            return libc(socket, reinterpret_cast<const sockaddr*>(&ipv6), sizeof(ipv6));
        }
    } else if (address->sa_family == AF_INET && length >= sizeof(sockaddr_in)) {
        sockaddr_in ipv4{};
        std::memcpy(&ipv4, address, sizeof(ipv4));
        if (ntohs(ipv4.sin_port) == place.port && ipv4.sin_addr.s_addr == htonl(INADDR_ANY)) {
            if (!place.v4) {
                errno = EADDRNOTAVAIL; // an address of IPv6 on a socket of IPv4
                return -1;
            }
            ipv4.sin_addr = place.ipv4;
            // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the API of sockets
            return libc(socket, reinterpret_cast<const sockaddr*>(&ipv4), sizeof(ipv4));
        }
    }
    return libc(socket, address, length);
}
