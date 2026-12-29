#include <string>
#include <vector>

#include "cmd/empiric/unit_client.h"
#include "unit.h"

namespace empiric::cmd::empiric {

    using empiricd::UnitMount;

    DOCTEST_TEST_CASE("tensor diff: 0 for close, 1 for different, 2 for trouble") {
        UnitClient client(UnitMount::Data("mul.pbtxt"), UnitMount::Server());
        const auto make = [&client](const std::string& x, const std::string& file) {
            // Beside the tree, which is made anew for each command.
            DOCTEST_REQUIRE(
                client
                    .Run(
                        {"node",
                         "run",
                         "nodes/y.pbtxt",
                         "-i",
                         "x=" + x,
                         "--output",
                         "y=@../" + file}
                    )
                    .code == 0
            );
        };
        const auto diff = [&client](std::vector<std::string> args) {
            args.insert(args.begin(), {"tensor", "diff"});

            return client.Run(args, "..");
        };
        make("[[1 2] [3 4]]", "a.npy");
        make("[[1 2] [3 4]]", "a.pb");
        make("[[1 2] [3 4.5]]", "b.npy");
        make("[[nan 2] [3 4]]", "n.npy");
        make("[1 2]", "v.npy");

        const UnitClient::Result same = diff({"a.npy", "a.pb"});
        DOCTEST_CHECK(same.code == 0);
        DOCTEST_CHECK(same.out.starts_with(
            "shape   [2 2]\ntype    float\n"
            "differ  0 of 2 columns, 0 of 4 values; atol 1e-08, rtol 1e-05\n"
        ));
        const UnitClient::Result other = diff({"a.npy", "b.npy"});
        DOCTEST_CHECK(other.code == 1);
        DOCTEST_CHECK(other.out == R"(shape   [2 2]
type    float
differ  1 of 2 columns, 1 of 4 values; atol 1e-08, rtol 1e-05

column  max  at  mean  rel    differ  nan
1       1    1   0.5   0.111  1       0
)");
        DOCTEST_CHECK(
            diff({"--all", "--field", "column,differ", "a.npy", "b.npy"}).out == "0\t0\n1\t1\n"
        );
        DOCTEST_CHECK(diff({"--atol", "1", "a.npy", "b.npy"}).code == 0);
        // A NaN in one file counts, and is no difference of numbers.
        const UnitClient::Result nan = diff({"--field", "column,max,differ,nan", "n.npy", "a.npy"});
        DOCTEST_CHECK(nan.code == 1);
        DOCTEST_CHECK(nan.out == "0\t0\t1\t1\n");
        DOCTEST_CHECK(diff({"n.npy", "n.npy"}).code == 0);
        const UnitClient::Result shapes = diff({"a.npy", "v.npy"});
        DOCTEST_CHECK(shapes.code == 2);
        DOCTEST_CHECK(shapes.err == "empiric error: the shapes differ: [2 2] and [2]\n");
        DOCTEST_CHECK(diff({"a.npy", "nope.npy"}).code == 2);
    }

}
