// An address to listen at, as --listen gives it, for empiricd and for
// TensorBoard alike: parsed, its missing parts from a default, checked free,
// and the process that holds it told when it is not. A port in use is an error:
// another is never picked instead, so a restart gets the same address.

#pragma once

#include <filesystem>
#include <optional>
#include <set>
#include <string>

namespace empiric::inner::endpoint {

    // A host, numeric and without brackets (127.0.0.1, ::1, 0.0.0.0), and a port.
    // A name such as localhost is not a host: what it resolves to depends on the
    // machine.
    struct Endpoint {
        // Reads `text` as <host>:<port>, <host> or :<port>; a part that is not
        // there is of `defaults`. A host is an address of IPv4 or IPv6, one of IPv6
        // in brackets: 127.0.0.1:1561, 0.0.0.0, [::1]:1561, [::], :1562. Throws
        // std::invalid_argument, `text` first, for one that is not such.
        static Endpoint Parse(const std::string& text, const Endpoint& defaults);

        // As --listen takes it: 127.0.0.1:1561, [::1]:1561.
        std::string Text() const;

        // Whether its port is free at its host: a socket binds there now, as a
        // server does, with SO_REUSEADDR, so a socket in TIME_WAIT of a stopped
        // server does not hold it. Only EADDRINUSE says no: an address that is not
        // of this machine is for the server to tell.
        bool Free() const;

        // Whether a socket connects now: a server answers there. At the loopback
        // for all the interfaces, 0.0.0.0 and ::.
        bool Answers() const;

        // The error for a port in use: "<endpoint> is in use[ by <holder>]", the
        // holder by /proc if a process of this user holds it, then a line "hint:"
        // with the next free port: "hint: --listen 127.0.0.1:1562 is free".
        std::string InUse() const;

        std::string host;
        int port = 0;

      private:
        // The ports tried after one in use.
        static constexpr int kTries = 100;

        static bool IsV4(const std::string& host);

        static bool IsV6(const std::string& host);

        static int PortOf(const std::string& text, const std::string& port);

        // The first port after this one that is Free(); none in the next kTries.
        std::optional<int> NextFree() const;

        // The process that listens at the port, by /proc/net/tcp and tcp6 and the
        // sockets in /proc/<pid>/fd, and its name: "empiricd 1234". None if no
        // process of this user does.
        std::optional<std::string> Holder() const;

        // The inodes of the sockets that listen at `port`, from a table of
        // /proc/net: its lines have local_address as HEX:PORT and st 0A, LISTEN.
        static std::set<std::string> Listening(const std::string& table, int port);

        // The name of a process: its program, or the script after an interpreter,
        // as tensorboard after python3.
        static std::string NameOf(const std::filesystem::path& process);
    };

}
