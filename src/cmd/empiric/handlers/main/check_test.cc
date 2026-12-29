#include <filesystem>
#include <string>

#include "cmd/empiric/unit_client.h"
#include "unit.h"

namespace empiric::cmd::empiric {

    using empiricd::UnitMount;

    // What `empiric check` prints of the graph `text`; "" and the code 0 for none.
    static std::string Checked(const std::string& text) {
        UnitClient client(text);
        const UnitClient::Result result = client.Run({"check"});
        DOCTEST_CHECK(result.code == (result.out.empty() ? 0 : 1));
        DOCTEST_CHECK(result.err.empty());

        return result.out;
    }

    DOCTEST_TEST_CASE("check: nothing of a graph that TensorFlow accepts") {
        for (const std::string graph :
             {"mul",
              "loop",
              "loop-many",
              "scopes",
              "square",
              "tables",
              "variables",
              "queue",
              "iterators",
              "summary"}) {
            DOCTEST_CAPTURE(graph);
            DOCTEST_CHECK(Checked(UnitMount::Data(graph + ".pbtxt")).empty());
        }
    }

    DOCTEST_TEST_CASE("check: all that is wrong, not what only takes it") {
        DOCTEST_CHECK(
            Checked(UnitMount::Data("broken.pbtxt")) ==
            "nodes/no_input.pbtxt: no node gone\n"
            "nodes/no_op.pbtxt: no op or function NoSuchOp\n"
            "nodes/no_function.pbtxt: f: no function Gone; empiric fn mk makes it\n"
            "nodes/wrong_type.pbtxt: takes x as double, it is float\n"
            "library/Broken/nodes/neg.pbtxt: no node gone\n"
        );
        // Once of a node that takes x twice.
        DOCTEST_CHECK(Checked(R"(
                node { name: "x" op: "Placeholder" attr { key: "dtype" value { type: DT_DOUBLE } } }
                node { name: "y" op: "Mul" input: "x" input: "x" attr { key: "T" value { type: DT_FLOAT } } }
            )") == "nodes/y.pbtxt: takes x as float, it is double\n");
    }

    DOCTEST_TEST_CASE("check: what is wrong in a node itself, and a ret of no node") {
        DOCTEST_CHECK(
            Checked(R"(
                node { name: "x" op: "Placeholder" attr { key: "dtype" value { type: DT_FLOAT } } }
                node { name: "no_dtype" op: "Placeholder" }
                node { name: "extra" op: "Neg" input: "x" attr { key: "nope" value { i: 1 } } }
                node { name: "count" op: "Mul" input: "x" attr { key: "T" value { type: DT_FLOAT } } }
                node { name: "output" op: "Neg" input: "x:1" }
                library { function {
                    signature {
                        name: "F"
                        input_arg { name: "a" type: DT_FLOAT }
                        output_arg { name: "b" type: DT_FLOAT }
                    }
                    ret { key: "b" value: "gone:y:0" }
                } }
            )") ==
            "nodes/no_dtype.pbtxt: Placeholder needs the attribute dtype\n"
            "nodes/extra.pbtxt: Neg has no attribute nope\n"
            "nodes/count.pbtxt: Mul takes 2 inputs, the node has 1\n"
            "nodes/output.pbtxt: no output x:1\n"
            "library/F/function.pbtxt: ret: no node gone\n"
        );
    }

    DOCTEST_TEST_CASE("check: what only TensorFlow finds, once there is nothing else") {
        DOCTEST_CHECK(Checked(R"(
                node {
                    name: "a"
                    op: "Placeholder"
                    attr { key: "dtype" value { type: DT_FLOAT } }
                    attr { key: "shape" value { shape { dim { size: 2 } dim { size: 3 } } } }
                }
                node { name: "m" op: "MatMul" input: "a" input: "a" }
            )")
                          .starts_with("nodes: Dimensions must be equal"));
        DOCTEST_CHECK(
            Checked(R"(
                node { name: "a" op: "Neg" input: "b" attr { key: "T" value { type: DT_FLOAT } } }
                node { name: "b" op: "Neg" input: "a" attr { key: "T" value { type: DT_FLOAT } } }
            )")
                .find("cycle") != std::string::npos
        );
        // A function that no node calls.
        DOCTEST_CHECK(Checked(R"(
                library { function {
                    signature {
                        name: "F"
                        input_arg { name: "a" type: DT_FLOAT }
                        output_arg { name: "b" type: DT_DOUBLE }
                    }
                    node_def { name: "neg" op: "Neg" input: "a" }
                    ret { key: "b" value: "neg:y:0" }
                } }
            )")
                          .starts_with("library/F/function.pbtxt: "));
    }

    DOCTEST_TEST_CASE("check: from anywhere in the mount") {
        UnitClient client("node { name: \"n\" op: \"Neg\" input: \"gone\" }");
        DOCTEST_CHECK(client.Run({"check"}, "nodes").out == "n.pbtxt: no node gone\n");
        DOCTEST_CHECK(
            client.Run({"check", "nodes/n.pbtxt"}).out == "nodes/n.pbtxt: no node gone\n"
        );
        const std::string root = client.root().string();
        DOCTEST_CHECK(client.Run({"check", root}).out == root + "/nodes/n.pbtxt: no node gone\n");
        const UnitClient::Result out = client.Run(
            {"check", std::filesystem::current_path().string()}
        );
        DOCTEST_CHECK(out.code == 1);
        DOCTEST_CHECK(out.err.find("not in a mount of empiricd") != std::string::npos);
        DOCTEST_CHECK(
            client.Run({"check", "nope"}).err == "empiric error: nope: no such file or directory\n"
        );
    }

}
