#include <string>
#include <vector>

#include "cmd/empiric/unit_client.h"
#include "unit.h"

namespace empiric::cmd::empiric {

    using empiricd::UnitMount;
    using Args = std::vector<std::string>;

    static bool Contains(const std::string& text, const std::string& part) {
        return text.find(part) != std::string::npos;
    }

    DOCTEST_TEST_CASE("node mk: a node, its attributes inferred") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        const Args args = {"node", "mk", "nodes/z.pbtxt", "AddN", "--input", "y", "--input", "w"};
        Args dry = args;
        dry.emplace_back("--dry-run");
        const UnitClient::Result printed = client.Run(dry);
        DOCTEST_CHECK(printed.code == 0);
        DOCTEST_CHECK(Contains(printed.out, "attr { key: \"N\" value { i: 2 } }"));
        DOCTEST_CHECK_FALSE(client.mount().Has("/nodes/z.pbtxt"));
        DOCTEST_CHECK(client.Run(args).code == 0);
        DOCTEST_CHECK(client.mount().Get("/nodes/z.pbtxt") == printed.out);
        // It does not replace a node.
        const UnitClient::Result again = client.Run(args);
        DOCTEST_CHECK(again.code == 1);
        DOCTEST_CHECK(Contains(again.err, "the node exists"));
    }

    DOCTEST_TEST_CASE("node mk: a node wrong in itself is refused") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        const auto refused = [&client](int code, const Args& args, const std::string& why) {
            const UnitClient::Result result = client.Run(args);
            DOCTEST_CAPTURE(result.err);
            DOCTEST_CHECK(result.code == code);
            DOCTEST_CHECK(Contains(result.err, why));
            DOCTEST_CHECK_FALSE(client.mount().Has("/nodes/z.pbtxt"));
        };
        refused(
            2,
            {"node",
             "mk",
             "nodes/z.pbtxt",
             "Mul",
             "--input",
             "x",
             "--input",
             "w",
             "--attr",
             "foo=1"},
            "Mul has no attribute foo; it has T"
        );
        refused(
            1,
            {"node", "mk", "nodes/z.pbtxt", "matmul"},
            "no op matmul in TensorFlow\nhint: did you mean MatMul?"
        );
        refused(1, {"node", "mk", "nodes/z.pbtxt", "NoSuchOp"}, "no op NoSuchOp in TensorFlow");
        refused(
            1,
            {"node", "mk", "--dry-run", "nodes/z.pbtxt", "Neg", "--input", "x", "--input", "w"},
            "z: Neg takes 1 inputs, the node has 2"
        );
    }

    DOCTEST_TEST_CASE("node mk: a type guessed from the value is a note when it is int32") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(
            client.Run({"node", "mk", "nodes/c.pbtxt", "Const", "--attr", "value=[1 2]"}).err ==
            "empiric note: c is int32, guessed from the value\n"
            "hint: --attr dtype=float makes it float\n"
        );
        DOCTEST_CHECK(client
                          .Run(
                              {"node",
                               "mk",
                               "nodes/f.pbtxt",
                               "Const",
                               "--attr",
                               "dtype=float",
                               "--attr",
                               "value=[1 2]"}
                          )
                          .err.empty());
        DOCTEST_CHECK(client
                          .Run({"node", "mk", "nodes/g.pbtxt", "Const", "--attr", "value=[1.5 2]"})
                          .err.empty());
        DOCTEST_CHECK(Contains(client.mount().Get("/nodes/f.pbtxt"), "float_val: 1"));
    }

    DOCTEST_TEST_CASE("node mk: what does not fit is a note, and the node is made") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        const UnitClient::Result gone = client.Run(
            {"node", "mk", "nodes/z.pbtxt", "Mul", "--input", "y", "--input", "nope"}
        );
        DOCTEST_CHECK(gone.code == 0);
        DOCTEST_CHECK(gone.err == "empiric note: z: no node nope\n");
        DOCTEST_CHECK(Contains(client.mount().Get("/nodes/z.pbtxt"), "input: \"nope\""));

        client.Run({"node", "mk", "nodes/c.pbtxt", "Const", "--attr", "value=1"});
        const UnitClient::Result types = client.Run(
            {"node", "mk", "nodes/a.pbtxt", "AddN", "--input", "y", "--input", "c"}
        );
        DOCTEST_CHECK(types.code == 0);
        DOCTEST_CHECK(
            types.err ==
            "empiric note: a: inputs disagree on T: y is float, c is int32\n"
            "hint: empiric node ch nodes/c.pbtxt --attr dtype=float\n"
        );
        DOCTEST_CHECK(client.mount().Has("/nodes/a.pbtxt"));
        // The first input may be the one to change.
        DOCTEST_CHECK(
            client.Run({"node", "mk", "-n", "nodes/m.pbtxt", "Mul", "--input", "c", "--input", "y"})
                .err ==
            "empiric note: m: inputs disagree on T: c is int32, y is float\n"
            "hint: empiric node ch nodes/c.pbtxt --attr dtype=float\n"
        );
        // The output of an op with no dtype is cast.
        client.Run({"node", "mk", "nodes/s.pbtxt", "Square", "--input", "c"});
        DOCTEST_CHECK(
            client.Run({"node", "mk", "-n", "nodes/m.pbtxt", "Mul", "--input", "x", "--input", "s"})
                .err ==
            "empiric note: m: inputs disagree on T: x is float, s is int32\n"
            "hint: a Cast of it: empiric node mk nodes/s_float.pbtxt Cast --input s --attr "
            "DstT=float\n"
        );
    }

    DOCTEST_TEST_CASE("node mk: a shape that does not fit is a note") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        client.Run(
            {"node",
             "mk",
             "nodes/a.pbtxt",
             "Placeholder",
             "--attr",
             "dtype=float",
             "--attr",
             "shape=[2 3]"}
        );
        const UnitClient::Result result = client.Run(
            {"node", "mk", "--dry-run", "nodes/m.pbtxt", "MatMul", "--input", "a", "--input", "a"}
        );
        DOCTEST_CHECK(result.code == 0);
        DOCTEST_CHECK(Contains(result.err, "empiric note: m: Dimensions must be equal"));
    }

    DOCTEST_TEST_CASE("node mk: a scope that is missing is made only when asked") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        const Args args = {"node", "mk", "nodes/a/b/q.pbtxt", "Neg", "--input", "y"};
        const auto with = [&args](const std::vector<std::string>& more) {
            Args all = args;
            all.insert(all.end(), more.begin(), more.end());

            return all;
        };
        const UnitClient::Result missing = client.Run(args);
        DOCTEST_CHECK(missing.code == 1);
        DOCTEST_CHECK(Contains(missing.err, "no scope nodes/a/b; --mkdir makes it"));
        // Neither a refused node nor a dry run makes one.
        DOCTEST_CHECK(client.Run(with({"--mkdir", "--input", "x"})).code == 1);
        DOCTEST_CHECK(client.Run(with({"--mkdir", "--dry-run"})).code == 0);
        DOCTEST_CHECK_FALSE(client.mount().Has("/nodes/a"));
        DOCTEST_CHECK(client.Run(with({"--mkdir"})).code == 0);
        DOCTEST_CHECK(client.mount().Names("/nodes/a") == "b");
        DOCTEST_CHECK(client.mount().Names("/nodes/a/b") == "q.pbtxt");
    }

    DOCTEST_TEST_CASE("node mk, ch: what is broken elsewhere does not matter") {
        UnitClient client(UnitMount::Data("broken.pbtxt"));
        const std::vector<Args> commands = {
            {"node", "mk", "-n", "nodes/k.pbtxt", "Neg", "--input", "y"},
            {"node", "mk", "-n", "nodes/k.pbtxt", "Outer", "--input", "y"},
            {"node", "ch", "-n", "nodes/w.pbtxt", "--attr", "value=5"},
            {"node", "ch", "-n", "nodes/y.pbtxt", "--input", "1=x"},
            {"node", "mk", "-n", "library/Outer/nodes/k.pbtxt", "Neg", "--input", "call"},
            {"node", "mk", "-n", "library/Broken/nodes/k.pbtxt", "Neg", "--input", "a"},
            {"fn",
             "mk",
             "-n",
             "library/Same",
             "--input",
             "x:float",
             "--output",
             "y:float",
             "--ret",
             "y=x"},
            {"fn", "ch", "-n", "library/Outer", "--output", "c:float", "--ret", "c=a"},
        };
        for (const Args& args : commands) {
            const std::string what = args[0] + " " + args[1] + " " + args[3];
            DOCTEST_CAPTURE(what);
            const UnitClient::Result result = client.Run(args);
            DOCTEST_CHECK(result.code == 0);
            DOCTEST_CHECK(result.err.empty());
            DOCTEST_CHECK_FALSE(result.out.empty());
        }
        DOCTEST_CHECK(Contains(
            client.Run(commands[0]).out,
            "input: \"y\"\n  attr { key: \"T\" value { type: DT_FLOAT } }"
        ));
    }

    DOCTEST_TEST_CASE("node mk, ch, rm: in the body of a function") {
        UnitClient client(UnitMount::Data("square.pbtxt"));
        UnitMount& mount = client.mount();
        const std::string body = "library/SquareOf/nodes/";
        const auto error = [&client](const Args& args) {
            const UnitClient::Result result = client.Run(args);

            return result.code == 1 ? result.err : "no error";
        };
        // It does not run, so it has no shebang.
        DOCTEST_CHECK(client.Run({"node", "mk", "-n", body + "n.pbtxt", "Neg", "--input", "mul"})
                          .out.starts_with("node {\n"));
        DOCTEST_CHECK(
            client.Run({"node", "mk", body + "n.pbtxt", "Neg", "--input", "mul"}).code == 0
        );
        // The input is in the form of a body.
        DOCTEST_CHECK(Contains(mount.Get("/" + body + "n.pbtxt"), "input: \"mul:z:0\""));
        DOCTEST_CHECK(Contains(
            error({"node", "mk", body + "q.pbtxt", "Neg", "--input", "mul:1"}),
            "mul:1: mul has 1 outputs, of its op Mul"
        ));
        DOCTEST_CHECK(
            client
                .Run(
                    {"node",
                     "mk",
                     "-n",
                     body + "q.pbtxt",
                     "AddV2",
                     "--input",
                     "x",
                     "--input",
                     "x",
                     "--attr",
                     "T=int32"}
                )
                .err == "empiric note: q: takes x as int32, it is float\n"
        );
        DOCTEST_CHECK(Contains(
            error({"node", "mk", "library/Nope/nodes/a.pbtxt", "NoOp"}),
            "no function Nope; mkdir library/Nope makes it"
        ));
        DOCTEST_CHECK(
            client.Run({"node", "mk", "nodes/z.pbtxt", "SquareOf", "--input", "y"}).code == 0
        );
        DOCTEST_CHECK(Contains(
            error({"node", "rm", body + "mul.pbtxt"}),
            "an input of other nodes, which stay:\n  " + body + "n.pbtxt"
        ));
        DOCTEST_CHECK(Contains(
            error({"node", "rm", "--recursive", body + "mul.pbtxt"}),
            body + "mul.pbtxt: in the ret of the function SquareOf, which stays"
        ));
        DOCTEST_CHECK(
            Contains(error({"node", "rm", body + "n.pbtxt", "nodes/z.pbtxt"}), "of another area")
        );
        DOCTEST_CHECK(client.Run({"node", "ch", body + "n.pbtxt", "--input", "0=x"}).code == 0);
        DOCTEST_CHECK(Contains(mount.Get("/" + body + "n.pbtxt"), "input: \"x\""));
        DOCTEST_CHECK(client.Run({"node", "rm", body + "n.pbtxt"}).code == 0);
        DOCTEST_CHECK(mount.Names("/library/SquareOf/nodes") == "mul.pbtxt");
        // The types are inferred, and an output has its name.
        DOCTEST_CHECK(
            client.Run({"node", "mk", body + "s.pbtxt", "AddN", "--input", "x", "--input", "x"})
                .code == 0
        );
        DOCTEST_CHECK(Contains(mount.Get("/" + body + "s.pbtxt"), "key: \"N\" value { i: 2 }"));
        DOCTEST_CHECK(Contains(mount.Get("/" + body + "s.pbtxt"), "value { type: DT_FLOAT }"));
        DOCTEST_CHECK(
            client.Run({"node", "mk", body + "t.pbtxt", "Neg", "--input", "s"}).code == 0
        );
        DOCTEST_CHECK(Contains(mount.Get("/" + body + "t.pbtxt"), "input: \"s:sum:0\""));
    }

}
