// The address the server of TensorFlow listens at. TensorFlow has no option
// for it: GrpcServer::Init() listens at "0.0.0.0:<port>", all the interfaces,
// whatever the ServerDef says. So empiricd defines bind() itself (listen.cc):
// the dynamic linker gives it to libtensorflow before the bind() of libc, and
// it puts the address of --host in place of "all the interfaces" for the port
// of the server, then calls the bind() of libc.
//
// gRPC makes one socket of IPv6 for both families (IPV6_V6ONLY off) and binds
// it to [::]:<port>. An address of IPv4 goes there mapped, ::ffff:127.0.0.1,
// which takes IPv4 to that address only. Without IPv6, gRPC binds a socket of
// IPv4 to 0.0.0.0:<port>: it gets the address of IPv4, and an address of IPv6
// fails with EADDRNOTAVAIL. test/listen-*.test.sh check where it listens.

#pragma once

#include <string>

namespace empiric::listen {

// Has the server listen at `host`, a numeric address of IPv4 or IPv6, on
// `port`: "127.0.0.1", "::1", or "0.0.0.0" and "::" for all the interfaces.
// Call it before the server starts. Throws std::invalid_argument for a host
// that is not such an address.
void At(const std::string& host, int port);

// The host and port as in an address of gRPC: "127.0.0.1:1561",
// "[::1]:1561"; "localhost:1561" for all the interfaces.
std::string Address(const std::string& host, int port);

} // namespace empiric::listen
