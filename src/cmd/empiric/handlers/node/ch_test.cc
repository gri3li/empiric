#include <string>
#include <vector>

#include "cmd/empiric/unit_client.h"
#include "unit.h"

namespace empiric::cmd::empiric {

    using empiricd::UnitMount;

    static bool Contains(const std::string& text, const std::string& part) {
        return text.find(part) != std::string::npos;
    }

    DOCTEST_TEST_CASE("node ch: the inputs, and N is inferred anew") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        client.Run({"node", "mk", "nodes/z.pbtxt", "AddN", "--input", "x", "--input", "w"});
        DOCTEST_CHECK(client.Run({"node", "ch", "nodes/z.pbtxt", "--add-input", "w"}).code == 0);
        DOCTEST_CHECK(Contains(client.mount().Get("/nodes/z.pbtxt"), "key: \"N\" value { i: 3 }"));
        DOCTEST_CHECK(client.Run({"node", "ch", "nodes/z.pbtxt", "--rm-input", "0"}).code == 0);
        DOCTEST_CHECK(Contains(
            client.mount().Get("/nodes/z.pbtxt"),
            "op: \"AddN\"\n  input: \"w\"\n  input: \"w\"\n"
        ));
        DOCTEST_CHECK(client.Run({"node", "ch", "nodes/y.pbtxt", "--input", "1=z"}).code == 0);
        DOCTEST_CHECK(
            Contains(client.mount().Get("/nodes/y.pbtxt"), "input: \"x\"\n  input: \"z\"\n")
        );
        const UnitClient::Result index = client.Run(
            {"node", "ch", "nodes/y.pbtxt", "--input", "5=x"}
        );
        DOCTEST_CHECK(index.code == 2);
        DOCTEST_CHECK(Contains(index.err, "y has 2 inputs, 0 to 1"));
        const UnitClient::Result gone = client.Run(
            {"node", "ch", "nodes/nope.pbtxt", "--attr", "T=float"}
        );
        DOCTEST_CHECK(gone.code == 1);
        DOCTEST_CHECK(Contains(gone.err, "no node; empiric node mk makes it"));
    }

    DOCTEST_TEST_CASE("node ch: an attribute, and the rest of the node stays") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(client.Run({"node", "ch", "nodes/w.pbtxt", "--attr", "value=5"}).code == 0);
        const std::string w = client.mount().Get("/nodes/w.pbtxt");
        DOCTEST_CHECK(Contains(w, "op: \"Const\""));
        DOCTEST_CHECK(Contains(w, "float_val: 5"));
        DOCTEST_CHECK(client.Run({"node", "ch", "nodes/w.pbtxt", "--device", "/cpu:0"}).code == 0);
        DOCTEST_CHECK(Contains(client.mount().Get("/nodes/w.pbtxt"), "device: \"/cpu:0\""));
        DOCTEST_CHECK(Contains(client.mount().Get("/nodes/w.pbtxt"), "float_val: 5"));
    }

    DOCTEST_TEST_CASE("node ch: a new dtype converts the value") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        client.Run({"node", "mk", "nodes/c.pbtxt", "Const", "--attr", "value=[[1 2] [3 4]]"});
        const UnitClient::Result bad = client.Run(
            {"node", "ch", "nodes/c.pbtxt", "--attr", "value=1.5"}
        );
        DOCTEST_CHECK(bad.code == 2);
        DOCTEST_CHECK(Contains(bad.err, "the node is of int32, --attr dtype=... changes it"));
        DOCTEST_CHECK(
            client.Run({"node", "ch", "nodes/c.pbtxt", "--attr", "dtype=float"}).code == 0
        );
        const std::string c = client.mount().Get("/nodes/c.pbtxt");
        DOCTEST_CHECK(Contains(c, "key: \"dtype\" value { type: DT_FLOAT }"));
        DOCTEST_CHECK(Contains(c, "float_val: 4"));
        DOCTEST_CHECK_FALSE(Contains(c, "int_val"));
        // Both at once: the value is read by the new one.
        client.Run({"node", "ch", "nodes/c.pbtxt", "--attr", "dtype=float", "--attr", "value=1.5"});
        DOCTEST_CHECK(Contains(client.mount().Get("/nodes/c.pbtxt"), "float_val: 1.5"));
        const UnitClient::Result loss = client.Run(
            {"node", "ch", "nodes/c.pbtxt", "--attr", "dtype=int32"}
        );
        DOCTEST_CHECK(loss.code == 2);
        DOCTEST_CHECK(Contains(loss.err, "the value 1.5 of the tensor of float is not an int32"));
    }

    DOCTEST_TEST_CASE("node ch: what does not fit is a note, of what takes the node too") {
        UnitClient client(UnitMount::Data("broken.pbtxt"));
        const UnitClient::Result type = client.Run(
            {"node", "ch", "nodes/x.pbtxt", "--attr", "dtype=double"}
        );
        DOCTEST_CHECK(type.code == 0);
        DOCTEST_CHECK(
            type.err ==
            "empiric note: nodes/y.pbtxt: takes w as double, it is float\n"
            "nodes/z.pbtxt: takes y as float, it is double\n"
            "nodes/wrong_function.pbtxt: takes x as float, it is double\n"
        );
        DOCTEST_CHECK(Contains(client.mount().Get("/nodes/x.pbtxt"), "DT_DOUBLE"));
        const UnitClient::Result function = client.Run(
            {"fn", "ch", "--dry-run", "library/Outer", "--rm-input", "a"}
        );
        DOCTEST_CHECK(function.code == 0);
        DOCTEST_CHECK(
            function.err ==
            "empiric note: nodes/z.pbtxt: Outer takes 0 inputs, the node has 1\n"
            "library/Outer/nodes/call.pbtxt: no node a\n"
        );
    }

    DOCTEST_TEST_CASE("node ch: one node mends another, as check tells") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        client.Run({"node", "mk", "nodes/c.pbtxt", "Const", "--attr", "value=1"});
        DOCTEST_CHECK(Contains(
            client.Run({"node", "ch", "nodes/y.pbtxt", "--input", "1=c"}).err,
            "empiric note: y: inputs disagree on T: x is float, c is int32"
        ));
        const UnitClient::Result broken = client.Run({"check"});
        DOCTEST_CHECK(broken.code == 1);
        DOCTEST_CHECK(broken.out == "nodes/y.pbtxt: takes c as float, it is int32\n");
        client.Run({"node", "ch", "nodes/c.pbtxt", "--attr", "dtype=float"});
        const UnitClient::Result whole = client.Run({"check"});
        DOCTEST_CHECK(whole.code == 0);
        DOCTEST_CHECK(whole.out.empty());
    }

}
