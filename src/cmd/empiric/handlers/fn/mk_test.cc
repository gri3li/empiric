#include <string>
#include <vector>

#include "cmd/empiric/unit_client.h"
#include "unit.h"

namespace empiric::cmd::empiric {

    using empiricd::UnitMount;

    // The error of `empiric fn <args>`, which changes nothing.
    static std::string Refused(UnitClient& client, int code, std::vector<std::string> args) {
        args.insert(args.begin(), "fn");
        const std::string before = client.mount().File();
        const UnitClient::Result result = client.Run(args);
        DOCTEST_CHECK(result.code == code);
        DOCTEST_CHECK(client.mount().File() == before);

        return result.err;
    }

    static bool Contains(const std::string& text, const std::string& part) {
        return text.find(part) != std::string::npos;
    }

    DOCTEST_TEST_CASE("fn mk: the text of a function with no body") {
        UnitClient client(UnitMount::Data("square.pbtxt"));
        DOCTEST_CHECK(
            client
                .Run(
                    {"fn",
                     "mk",
                     "-n",
                     "library/Same",
                     "--input",
                     "x:float",
                     "--output",
                     "y:float",
                     "--ret",
                     "y=x"}
                )
                .out == R"(signature {
  name: "Same"
  input_arg { name: "x" type: DT_FLOAT }
  output_arg { name: "y" type: DT_FLOAT }
}
ret { key: "y" value: "x" }
)"
        );
        DOCTEST_CHECK(client.mount().Names("/library") == "SquareOf");
        DOCTEST_CHECK(Contains(
            Refused(client, 2, {"mk", "library/F", "--input", "x:float", "--output", "y:float"}),
            "y: an output returns nothing"
        ));
        DOCTEST_CHECK(
            Contains(Refused(client, 1, {"mk", "library/MatMul"}), "MatMul is an op of TensorFlow")
        );
        DOCTEST_CHECK(
            Contains(Refused(client, 1, {"mk", "library/SquareOf"}), "the function exists")
        );
    }

    DOCTEST_TEST_CASE("fn ch: the arguments, the outputs and the ret") {
        UnitClient client(UnitMount::Data("square.pbtxt"));
        const std::string f = "library/SquareOf";
        const std::string file = "/" + f + "/function.pbtxt";
        // An output by its short form, as in the graph.
        client.Run({"node", "mk", f + "/nodes/s.pbtxt", "AddN", "--input", "x", "--input", "x"});
        DOCTEST_CHECK(client.Run({"fn", "ch", f, "--ret", "y=s"}).code == 0);
        DOCTEST_CHECK(Contains(client.mount().Get(file), "ret { key: \"y\" value: \"s:sum:0\" }"));
        DOCTEST_CHECK(client.Run({"fn", "ch", f, "--output", "z:float", "--ret", "z=x"}).code == 0);
        DOCTEST_CHECK(Contains(client.mount().Get(file), "ret { key: \"z\" value: \"x\" }"));
        DOCTEST_CHECK(client.Run({"fn", "ch", f, "--rm-output", "z"}).code == 0);
        DOCTEST_CHECK_FALSE(Contains(client.mount().Get(file), "\"z\""));
        DOCTEST_CHECK(client.mount().Names("/" + f + "/nodes") == "mul.pbtxt s.pbtxt");
        DOCTEST_CHECK(Contains(Refused(client, 2, {"ch", f, "--ret", "z=s"}), "no output z"));
    }

    DOCTEST_TEST_CASE("fn rm: a function that is called stays") {
        UnitClient client(UnitMount::Data("square.pbtxt"));
        DOCTEST_CHECK(
            Refused(client, 1, {"rm", "library/SquareOf"}) ==
            "empiric error: library/SquareOf: called by nodes, which stay:\n  nodes/y.pbtxt\n"
            "hint: --recursive removes them too\n"
        );
        DOCTEST_CHECK(
            client.Run({"fn", "rm", "--recursive", "--dry-run", "library/SquareOf"}).out ==
            "nodes/y.pbtxt\nlibrary/SquareOf/nodes/mul.pbtxt\nlibrary/SquareOf/\n"
        );
        DOCTEST_CHECK(client.mount().Names("/nodes") == "x.pbtxt y.pbtxt");
    }

    DOCTEST_TEST_CASE("fn mk --from: what changes, and what is refused") {
        UnitClient client(UnitMount::Data("scopes.pbtxt"));
        const std::string from = "nodes/layer";
        DOCTEST_CHECK(
            client.Run({"fn", "mk", "-n", "library/L", "--from", from, "--call", "call"}).out ==
            "mk library/L/function.pbtxt\n"
            "mk library/L/nodes/c.pbtxt\n"
            "mk library/L/nodes/mul.pbtxt\n"
            "mk nodes/call.pbtxt\n"
            "rm nodes/layer/c.pbtxt\n"
            "rm nodes/layer/mul.pbtxt\n"
            "ch nodes/layer.pbtxt\n"
        );
        const auto refused = [&client](int code, std::vector<std::string> args) {
            args.insert(args.begin(), {"mk", "-n", "library/L"});

            return Refused(client, code, args);
        };
        // The scope has the name of a node, and so has the call by default.
        DOCTEST_CHECK(
            Contains(refused(1, {"--from", from}), "a node layer exists; --call names the call")
        );
        DOCTEST_CHECK(Contains(
            refused(2, {"--from", from, "--input", "x:float"}),
            "no --input, --output or --ret"
        ));
        DOCTEST_CHECK(Contains(
            refused(2, {"--from", from, "--from-loop", from}),
            "--from or --from-loop, not both"
        ));
        DOCTEST_CHECK(Contains(refused(2, {"--cond", "C"}), "only with --from-loop"));
        DOCTEST_CHECK(Contains(refused(1, {"--from", "nodes/nope"}), "no node of nope"));
        DOCTEST_CHECK(
            Contains(refused(1, {"--from-loop", from, "--call", "l"}), "no loop in layer")
        );
    }

}
