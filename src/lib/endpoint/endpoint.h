// An address to listen at, as --listen gives it, for empiricd and for
// TensorBoard alike: parsed, its missing parts from a default, checked free,
// and the process that holds it when it is not.

#pragma once

#include <optional>
#include <string>
#include <sys/types.h>

namespace empiric::endpoint {

// A host, numeric and without brackets (127.0.0.1, ::1, 0.0.0.0), and a port.
struct Endpoint {
    std::string host;
    int port = 0;
};

// Reads `text` as <host>:<port>, <host> or :<port>; a part that is not there
// is of `defaults`. A host is an address of IPv4 or IPv6, one of IPv6 in
// brackets: 127.0.0.1:1561, 0.0.0.0, [::1]:1561, [::], :1562. Throws
// std::invalid_argument, `text` first, for one that is not such.
Endpoint Parse(const std::string& text, const Endpoint& defaults);

// As --listen takes it: 127.0.0.1:1561, [::1]:1561.
std::string Text(const Endpoint& endpoint);

// Whether its port is free at its host: a socket binds there now, as a
// server does, with SO_REUSEADDR. Only EADDRINUSE says no: an address that
// is not of this machine is for the server to tell.
bool Free(const Endpoint& endpoint);

// Whether a socket connects to `endpoint` now: a server answers there. At
// the loopback for all the interfaces, 0.0.0.0 and ::.
bool Answers(const Endpoint& endpoint);

// The first port after that of `endpoint` that is Free() at its host; none in
// the next 100.
std::optional<int> NextFree(const Endpoint& endpoint);

// The process that listens at the port, by /proc/net/tcp and tcp6 and the
// sockets in /proc/<pid>/fd, and its name: "empiricd 1234", "tensorboard
// 5678". None if no process of this user does.
std::optional<std::string> Holder(int port);

// The error for a port in use: "<endpoint> is in use[ by <holder>]", then a
// line "hint:" with the port of NextFree(): "hint: --listen 127.0.0.1:1562
// is free".
std::string InUse(const Endpoint& endpoint);

} // namespace empiric::endpoint
