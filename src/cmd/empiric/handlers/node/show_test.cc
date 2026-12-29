#include <filesystem>
#include <string>
#include <vector>

#include "cmd/empiric/unit_client.h"
#include "unit.h"

namespace empiric::cmd::empiric {

    using empiricd::UnitMount;

    // What `empiric node show <args>` prints; its error if it has one.
    static std::string Show(
        UnitClient& client,
        std::vector<std::string> args,
        const std::string& dir = ""
    ) {
        args.insert(args.begin(), {"node", "show"});
        const UnitClient::Result result = client.Run(args, dir);

        return result.code == 0 ? result.out : result.err;
    }

    DOCTEST_TEST_CASE("node show: the fields, then the parts") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(Show(client, {"nodes/y.pbtxt"}) == R"(name    y
op      Mul
type    float
shape   -
device  -

inputs
├─ nodes/x.pbtxt  Placeholder float
└─ nodes/w.pbtxt  Const float

consumers
-

feeds
└─ nodes/x.pbtxt  Placeholder float
)");
        DOCTEST_CHECK(
            Show(client, {"--consumers", "nodes/x.pbtxt", "nodes/w.pbtxt"}) == R"(consumers
└─ nodes/y.pbtxt  Mul float

consumers
└─ nodes/y.pbtxt  Mul float
)"
        );
    }

    DOCTEST_TEST_CASE("node show: --field, a line a node, each node once") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        const std::string nodes = (client.root() / "nodes/").string();
        DOCTEST_CHECK(Show(client, {"--field", "name,op", "nodes/y.pbtxt"}) == "y\tMul\n");
        DOCTEST_CHECK(
            Show(
                client,
                {"--field", "name", "--field", "device", "nodes/x.pbtxt", "nodes/x.pbtxt"}
            ) == "x\t-\n"
        );
        DOCTEST_CHECK(
            Show(client, {"--field", "file,op,type", "nodes/w.pbtxt", "nodes/x.pbtxt"}) ==
            "nodes/w.pbtxt\tConst\tfloat\nnodes/x.pbtxt\tPlaceholder\tfloat\n"
        );
        // A path is as given: absolute, or relative to the working directory.
        DOCTEST_CHECK(
            Show(client, {"--field", "file", "--inputs", nodes + "y.pbtxt"}) ==
            (nodes + "x.pbtxt\n").append(nodes).append("w.pbtxt\n")
        );
        DOCTEST_CHECK(Show(client, {"--field", "file", "y.pbtxt"}, "nodes") == "y.pbtxt\n");
        const UnitClient::Result bad = client.Run(
            {"node", "show", "--field", "nope", "nodes/y.pbtxt"}
        );
        DOCTEST_CHECK(bad.code == 2);
        DOCTEST_CHECK(bad.err.find("nope not in") != std::string::npos);
    }

    DOCTEST_TEST_CASE("node show: a tree, one level or more, a node opened once") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        client.Run(
            {"node", "mk", "nodes/z.pbtxt", "AddN", "--input", "y", "--input", "y", "--input", "^w"}
        );
        DOCTEST_CHECK(Show(client, {"--inputs", "nodes/z.pbtxt"}) == R"(inputs
├─ nodes/y.pbtxt  Mul float …
├─ nodes/y.pbtxt (↑)
└─ ^nodes/w.pbtxt  Const float
)");
        const std::string all = R"(inputs
├─ nodes/y.pbtxt  Mul float
│  ├─ nodes/x.pbtxt  Placeholder float
│  └─ nodes/w.pbtxt  Const float
├─ nodes/y.pbtxt (↑)
└─ ^nodes/w.pbtxt (↑)
)";
        DOCTEST_CHECK(Show(client, {"--recursive", "--inputs", "nodes/z.pbtxt"}) == all);
        DOCTEST_CHECK(Show(client, {"--level", "2", "--inputs", "nodes/z.pbtxt"}) == all);
        DOCTEST_CHECK(Show(client, {"-R", "--consumers", "nodes/x.pbtxt"}) == R"(consumers
└─ nodes/y.pbtxt  Mul float
   └─ nodes/z.pbtxt  AddN float
)");
        DOCTEST_CHECK(Show(client, {"--consumers", "x.pbtxt"}, "nodes") == R"(consumers
└─ y.pbtxt  Mul float …
)");
        DOCTEST_CHECK(
            Show(client, {"-R", "--inputs", "--input", "x=3", "nodes/y.pbtxt"}) == R"(inputs
├─ nodes/x.pbtxt  Placeholder float (fed)
└─ nodes/w.pbtxt  Const float
)"
        );
        DOCTEST_CHECK(
            Show(client, {"--recursive", "--level", "2", "nodes/y.pbtxt"})
                .find("-L and -R: one or the other") != std::string::npos
        );
    }

    DOCTEST_TEST_CASE("node show: through scopes and control inputs") {
        UnitClient client(UnitMount::Data("scopes.pbtxt"));
        const auto files = [&client](std::vector<std::string> args) {
            args.insert(args.begin(), {"--field", "file"});

            return Show(client, args, "nodes");
        };
        DOCTEST_CHECK(
            files({"-R", "--inputs", "layer.pbtxt"}) == "layer/mul.pbtxt\nx.pbtxt\nlayer/c.pbtxt\n"
        );
        DOCTEST_CHECK(files({"--consumers", "layer/c.pbtxt"}) == "layer/mul.pbtxt\n");
        DOCTEST_CHECK(
            files({"-R", "--consumers", "layer/c.pbtxt"}) == "layer/mul.pbtxt\nlayer.pbtxt\n"
        );
        DOCTEST_CHECK(files({"--consumers", "x.pbtxt"}) == "layer/mul.pbtxt\nlayer.pbtxt\n");
    }

    DOCTEST_TEST_CASE("node show: the feeds of a run") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(Show(client, {"--feeds", "nodes/w.pbtxt"}) == "feeds\n-\n");
        client.Run(
            {"node",
             "mk",
             "nodes/p.pbtxt",
             "Placeholder",
             "--attr",
             "dtype=int32",
             "--attr",
             "shape=[? 3]"}
        );
        client.Run(
            {"node",
             "mk",
             "nodes/d.pbtxt",
             "PlaceholderWithDefault",
             "--input",
             "w",
             "--attr",
             "dtype=float",
             "--attr",
             "shape=[]"}
        );
        client.Run(
            {"node", "mk", "nodes/q.pbtxt", "AddN", "--input", "y", "--input", "d", "--input", "^p"}
        );
        DOCTEST_CHECK(Show(client, {"--feeds", "nodes/q.pbtxt"}) == R"(feeds
├─ nodes/x.pbtxt  Placeholder float
└─ nodes/p.pbtxt  Placeholder int32 [? 3]
)");
        DOCTEST_CHECK(
            Show(
                client,
                {"--feeds", "--field", "name,type,shape", "nodes/q.pbtxt", "nodes/y.pbtxt"}
            ) == "x\tfloat\t-\np\tint32\t[? 3]\n"
        );
        DOCTEST_CHECK(
            Show(client, {"--feeds", "--field", "name", "--input", "x=3", "nodes/q.pbtxt"}) == "p\n"
        );
        DOCTEST_CHECK(
            Show(client, {"nodes/y.pbtxt", "--input", "nope"}) ==
            "empiric error: --input nope: no node nope\n"
        );
    }

    DOCTEST_TEST_CASE("node show: the type is of the output of the op") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        client.Run(
            {"node",
             "mk",
             "nodes/v.pbtxt",
             "VarHandleOp",
             "--attr",
             "dtype=float",
             "--attr",
             "shape=[]"}
        );
        client.Run(
            {"node",
             "mk",
             "nodes/a.pbtxt",
             "AssignVariableOp",
             "--input",
             "v",
             "--input",
             "w",
             "--attr",
             "dtype=float"}
        );
        DOCTEST_CHECK(
            Show(
                client,
                {"--field", "name,type,shape", "nodes/v.pbtxt", "nodes/a.pbtxt", "nodes/y.pbtxt"}
            ) == "v\tresource\t-\na\t-\t-\ny\tfloat\t-\n"
        );
    }

    DOCTEST_TEST_CASE("node show: a node of a body, whose arguments are no nodes") {
        UnitClient client(UnitMount::Data("square.pbtxt"));
        const std::string mul = "library/SquareOf/nodes/mul.pbtxt";
        DOCTEST_CHECK(Show(client, {"--field", "name,op,file", mul}) == "mul\tMul\t" + mul + "\n");
        DOCTEST_CHECK(Show(client, {"--inputs", mul}) == "inputs\n-\n");
    }

    DOCTEST_TEST_CASE("node show: what is not there") {
        UnitClient client(UnitMount::Data("broken.pbtxt"));
        DOCTEST_CHECK(Show(client, {"--inputs", "-R", "nodes/bad.pbtxt"}) == R"(inputs
└─ nodes/no_input.pbtxt  Neg
   └─ nodes/gone.pbtxt  no such node
)");
        DOCTEST_CHECK(
            Show(client, {"--inputs", "--field", "name,op", "nodes/no_input.pbtxt"}) == "gone\t-\n"
        );
        DOCTEST_CHECK(
            Show(client, {"nodes/nope.pbtxt"}) ==
            "empiric error: nodes/nope.pbtxt: no such node in the graph\n"
        );
        const UnitClient::Result out = client.Run(
            {"node", "show", std::filesystem::absolute("tests/data/mul.pbtxt").string()}
        );
        DOCTEST_CHECK(out.code == 1);
        DOCTEST_CHECK(out.err.find("not a node of a mount of empiricd") != std::string::npos);
    }

}
