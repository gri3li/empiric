#include <string>
#include <vector>

#include "cmd/empiric/unit_client.h"
#include "unit.h"

namespace empiric::cmd::empiric {

    using empiricd::UnitMount;

    // square.pbtxt with Fourth(x) = SquareOf(SquareOf(x)).
    static std::string Graph() {
        std::string text = UnitMount::Data("square.pbtxt");
        const std::string library = "library {\n";
        return text.insert(text.find(library) + library.size(), R"(
            function {
                signature {
                    name: "Fourth"
                    input_arg { name: "x" type: DT_FLOAT }
                    output_arg { name: "y" type: DT_FLOAT }
                }
                node_def { name: "a" op: "SquareOf" input: "x" }
                node_def { name: "b" op: "SquareOf" input: "a:y:0" }
                ret { key: "y" value: "b:y:0" }
            }
        )");
    }

    static std::string Show(
        UnitClient& client,
        std::vector<std::string> args,
        const std::string& dir = ""
    ) {
        args.insert(args.begin(), {"fn", "show"});
        const UnitClient::Result result = client.Run(args, dir);

        return result.code == 0 ? result.out : result.err;
    }

    DOCTEST_TEST_CASE("fn show: the fields, then the parts") {
        UnitClient client(UnitMount::Data("square.pbtxt"));
        DOCTEST_CHECK(Show(client, {"library/SquareOf"}) == R"(name         SquareOf
signature    (x: float) -> y: float
file         library/SquareOf/function.pbtxt
description  -

inputs
  x  float

outputs
  y  float

ret
  y  mul:z:0

callers
  nodes/y.pbtxt  SquareOf

body
  library/SquareOf/nodes/mul.pbtxt  Mul
)");
        DOCTEST_CHECK(
            Show(client, {"library/Nope"}) ==
            "empiric error: library/Nope: no function Nope; empiric fn mk makes it\n"
        );
    }

    DOCTEST_TEST_CASE("fn show: some parts, of more functions") {
        UnitClient client(Graph());
        DOCTEST_CHECK(
            Show(client, {"--callers", "--ret", "library/Fourth", "library/SquareOf"}) == R"(ret
  y  b:y:0

callers
-

ret
  y  mul:z:0

callers
  nodes/y.pbtxt                 SquareOf
  library/Fourth/nodes/a.pbtxt  SquareOf
  library/Fourth/nodes/b.pbtxt  SquareOf
)"
        );
    }

    DOCTEST_TEST_CASE("fn show: --field, a line a function or a node, each once") {
        UnitClient client(Graph());
        const std::string f = "library/SquareOf";
        DOCTEST_CHECK(
            Show(
                client,
                {"--field", "name,signature,callers", "--field", "file", "library/Fourth", f}
            ) ==
            "Fourth\t(x: float) -> y: float\t0\tlibrary/Fourth/function.pbtxt\n"
            "SquareOf\t(x: float) -> y: float\t3\tlibrary/SquareOf/function.pbtxt\n"
        );
        DOCTEST_CHECK(
            Show(client, {"--body", "--field", "name,op,file", f, f}) ==
            "mul\tMul\tlibrary/SquareOf/nodes/mul.pbtxt\n"
        );
        DOCTEST_CHECK(Show(client, {"--callers", "--field", "name", f}) == "y\na\nb\n");
        const std::string absolute = (client.root() / f).string();
        DOCTEST_CHECK(
            Show(client, {"--field", "file", absolute}) == absolute + "/function.pbtxt\n"
        );
        const auto refused = [&client](const std::vector<std::string>& args) {
            const std::string error = Show(client, args);

            return error.starts_with("empiric error: ") ? error : "no error";
        };
        DOCTEST_CHECK(
            refused({"--field", "op", f})
                .find(
                    "op: no such field of a function: name, signature, callers, file, description"
                ) != std::string::npos
        );
        DOCTEST_CHECK(
            refused({"--body", "--field", "signature", f})
                .find("signature: no such field of a node: name, op, file") != std::string::npos
        );
        DOCTEST_CHECK(
            refused({"--inputs", "--field", "name", f}).find("not with --inputs") !=
            std::string::npos
        );
    }

    DOCTEST_TEST_CASE("fn show: the descriptions of the signature") {
        UnitClient client(UnitMount::Data("square.pbtxt"));
        DOCTEST_REQUIRE(client.mount().Put("/library/SquareOf/function.pbtxt", R"(
            signature {
                input_arg { name: "x" description: "Число." type: DT_FLOAT }
                output_arg { name: "y" description: "Его квадрат,\nне меньше нуля." type: DT_FLOAT }
                summary: "Квадрат числа."
                description: "Умножает x на себя."
            }
            ret { key: "y" value: "mul:z:0" }
        )") == 0);
        DOCTEST_CHECK(Show(client, {"library/SquareOf"}).starts_with(R"(name         SquareOf
signature    (x: float) -> y: float
file         library/SquareOf/function.pbtxt
description  Квадрат числа.

             Умножает x на себя.

inputs
  x  float  Число.

outputs
  y  float  Его квадрат,
            не меньше нуля.

)"));
        DOCTEST_CHECK(
            Show(client, {"--field", "description,name", "library/SquareOf"}) ==
            "Квадрат числа.\tSquareOf\n"
        );
    }

    DOCTEST_TEST_CASE("fn: a function is taken by its path, a name alone is refused") {
        UnitClient client(UnitMount::Data("square.pbtxt"));
        const auto name = [&client](const std::string& path, const std::string& dir = "") {
            return Show(client, {"--field", "name", path}, dir);
        };
        DOCTEST_CHECK(name("library/SquareOf/") == "SquareOf\n");
        DOCTEST_CHECK(name("library/SquareOf/function.pbtxt") == "SquareOf\n");
        DOCTEST_CHECK(name("SquareOf", "library") == "SquareOf\n");
        const std::string refused =
            "empiric error: SquareOf: not a function of library/ of a mount of empiricd\n";
        for (const std::string command : {"show", "ch", "rm"}) {
            DOCTEST_CAPTURE(command);
            DOCTEST_CHECK(
                client.Run({"fn", command, "SquareOf"}).err == refused + "hint: library/SquareOf\n"
            );
        }
        DOCTEST_CHECK(name("SquareOf", "nodes") == refused + "hint: ../library/SquareOf\n");
        DOCTEST_CHECK(
            client.Run({"fn", "mk", "Twice"}).err.find("hint: library/Twice") != std::string::npos
        );
        DOCTEST_CHECK(
            Show(client, {"--callers", "--field", "file", "../library/SquareOf"}, "nodes") ==
            "y.pbtxt\n"
        );
        DOCTEST_CHECK(
            name("./y.pbtxt", "nodes").find("y.pbtxt: not a function") != std::string::npos
        );
        // Out of a mount there is nothing to hint at.
        DOCTEST_CHECK(name("SquareOf", "..") == refused);
    }

}
