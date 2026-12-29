#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdexcept>
#include <string>
#include <sys/socket.h>
#include <unistd.h>

#include "inner/endpoint/endpoint.h"
#include "unit.h"

namespace empiric::inner::endpoint {

    static std::string Parsed(const std::string& text) {
        return Endpoint::Parse(text, {.host = "127.0.0.1", .port = 1561}).Text();
    }

    // The error of `text`, without `text` that starts it.
    static std::string Refused(const std::string& text) {
        try {
            return "no error: " + Parsed(text);
        } catch (const std::invalid_argument& error) {
            const std::string what = error.what();

            return what.starts_with(text + ": ") ? what.substr(text.size() + 2) : what;
        }
    }

    DOCTEST_TEST_CASE("Endpoint::Parse: what is not there is of the defaults") {
        DOCTEST_CHECK(Parsed("") == "127.0.0.1:1561");
        DOCTEST_CHECK(Parsed(":80") == "127.0.0.1:80");
        DOCTEST_CHECK(Parsed("0.0.0.0") == "0.0.0.0:1561");
        DOCTEST_CHECK(Parsed("10.0.0.1:80") == "10.0.0.1:80");
        DOCTEST_CHECK(Parsed("[::1]") == "[::1]:1561");
        DOCTEST_CHECK(Parsed("[::]:65535") == "[::]:65535");
        DOCTEST_CHECK(Parsed(":1") == "127.0.0.1:1");
    }

    DOCTEST_TEST_CASE("Endpoint::Parse: a bad host") {
        const std::string bad = "the host is not an address of IPv4 or IPv6";
        DOCTEST_CHECK(Refused("localhost:1561") == bad);
        DOCTEST_CHECK(Refused("127.0.0:1561") == bad);
        DOCTEST_CHECK(Refused("1561") == bad + "; a port alone is :1561");
        DOCTEST_CHECK(Refused("::1:1561") == "an address of IPv6 goes in brackets, [::1]:1561");
        DOCTEST_CHECK(Refused("[127.0.0.1]:1561") == "the host is not an address of IPv6");
        DOCTEST_CHECK(Refused("[]") == "the host is not an address of IPv6");
        DOCTEST_CHECK(Refused("[::1:1561") == "not [<host>]:<port>");
        DOCTEST_CHECK(Refused("[::1]1561") == "not [<host>]:<port>");
    }

    DOCTEST_TEST_CASE("Endpoint::Parse: a bad port") {
        for (const std::string port :
             {"", "0", "65536", "70000", "99999999999", "-1", "+1", "x", "80x", " 80"}) {
            DOCTEST_CAPTURE(port);
            DOCTEST_CHECK(Refused("127.0.0.1:" + port) == "the port is not in 1..65535");
            DOCTEST_CHECK(Refused("[::1]:" + port) == "the port is not in 1..65535");
        }
    }

    DOCTEST_TEST_CASE("Endpoint: a port that a socket listens at") {
        const int fd = socket(AF_INET, SOCK_STREAM | SOCK_CLOEXEC, 0);
        DOCTEST_REQUIRE(fd >= 0);
        sockaddr_in address{};
        address.sin_family = AF_INET;
        address.sin_addr.s_addr = htonl(INADDR_LOOPBACK); // and a free port
        socklen_t size = sizeof(address);
        // NOLINTNEXTLINE(cppcoreguidelines-pro-type-reinterpret-cast): the API of sockets
        auto* const any = reinterpret_cast<sockaddr*>(&address);
        DOCTEST_REQUIRE(bind(fd, any, size) == 0);
        DOCTEST_REQUIRE(getsockname(fd, any, &size) == 0);
        const Endpoint endpoint{.host = "127.0.0.1", .port = ntohs(address.sin_port)};
        DOCTEST_CHECK_FALSE(endpoint.Answers());
        DOCTEST_REQUIRE(listen(fd, 1) == 0);
        DOCTEST_CHECK_FALSE(endpoint.Free());
        DOCTEST_CHECK(endpoint.Answers());
        DOCTEST_CHECK(Endpoint{.host = "0.0.0.0", .port = endpoint.port}.Answers());
        const std::string text = endpoint.InUse();
        DOCTEST_CHECK(text.starts_with(
            endpoint.Text() + " is in use by unit " + std::to_string(getpid()) +
            "\nhint: --listen 127.0.0.1:"
        ));
        close(fd);
        DOCTEST_CHECK(endpoint.Free());
        DOCTEST_CHECK_FALSE(endpoint.Answers());
    }

}
