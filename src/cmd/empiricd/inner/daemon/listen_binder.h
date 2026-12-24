// The address the server of TensorFlow listens at. TensorFlow has no option
// for it: GrpcServer::Init() listens at "0.0.0.0:<port>", all the interfaces,
// whatever the ServerDef says. So empiricd defines bind() itself (listen_binder.cc):
// the dynamic linker gives it to libtensorflow before the bind() of libc, and
// it puts the address of --listen in place of "all the interfaces" for the port
// of the server, then calls the bind() of libc.
//
// gRPC makes one socket of IPv6 for both families (IPV6_V6ONLY off) and binds
// it to [::]:<port>. An address of IPv4 goes there mapped, ::ffff:127.0.0.1,
// which takes IPv4 to that address only. Without IPv6, gRPC binds a socket of
// IPv4 to 0.0.0.0:<port>: it gets the address of IPv4, and an address of IPv6
// fails with EADDRNOTAVAIL. tests/listen-*.test.sh check where it listens.
#pragma once

#include <netinet/in.h>
#include <string>
#include <sys/socket.h>

namespace empiric::cmd::empiricd::inner::daemon {

    class ListenBinder {
      public:
        // Has the server listen at `address`, "<host>:<port>": 127.0.0.1:1561,
        // [::1]:1561, an address of this machine, or 0.0.0.0:1561 and [::]:1561 for
        // all the interfaces. The host is numeric, and one of IPv6 is in brackets.
        // Call it before the server starts. Returns the address by which the server
        // reaches itself, as gRPC writes it: "127.0.0.1:1561", "[::1]:1561", and
        // "localhost:1561" for all the interfaces. Throws std::invalid_argument, the
        // address first, for one that is not such.
        std::string At(const std::string& address) const;

        // What the bind() of the process does.
        static int Bind(int socket, const sockaddr* address, socklen_t length);

      private:
        // What bind() puts in place of "all the interfaces" on the port.
        struct Place {
            bool set = false; // false: all the interfaces, as TensorFlow binds them
            int port = 0;
            bool v4 = false; // the host is of IPv4: `ipv4`, and `ipv6` mapped
            in_addr ipv4{};
            in6_addr ipv6{};
        };

        // Of the process, as bind() is: set once by At(), before the server starts
        // and makes threads; only read after.
        static Place place_;
    };

}
