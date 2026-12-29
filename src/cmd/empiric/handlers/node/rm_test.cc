#include <string>
#include <vector>

#include "cmd/empiric/unit_client.h"
#include "unit.h"

namespace empiric::cmd::empiric {

    using empiricd::UnitMount;

    DOCTEST_TEST_CASE("node rm: nodes that no other takes, together or alone") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(client.Run({"node", "rm", "nodes/x.pbtxt", "nodes/y.pbtxt"}).code == 0);
        DOCTEST_CHECK(client.mount().Names("/nodes") == "w.pbtxt");
        DOCTEST_CHECK(client.Run({"node", "rm", "w.pbtxt"}, "nodes").code == 0);
        DOCTEST_CHECK(client.mount().Names("/nodes").empty());
    }

    DOCTEST_TEST_CASE("node rm: refused, it removes none") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        const UnitClient::Result used = client.Run({"node", "rm", "x.pbtxt"}, "nodes");
        DOCTEST_CHECK(used.code == 1);
        DOCTEST_CHECK(
            used.err ==
            "empiric error: x.pbtxt: an input of other nodes, which stay:\n  y.pbtxt\n"
            "hint: --recursive removes them too; empiric node ch changes their inputs\n"
        );
        const UnitClient::Result gone = client.Run(
            {"node", "rm", "nodes/y.pbtxt", "nodes/nope.pbtxt"}
        );
        DOCTEST_CHECK(gone.code == 1);
        DOCTEST_CHECK(gone.err == "empiric error: nodes/nope.pbtxt: no such node in the graph\n");
        DOCTEST_CHECK(client.mount().Names("/nodes") == "w.pbtxt x.pbtxt y.pbtxt");
    }

    DOCTEST_TEST_CASE("node rm: --recursive takes what takes the node, by a control input too") {
        UnitClient client(UnitMount::Data("mul.pbtxt"));
        client.Run({"node", "mk", "nodes/z.pbtxt", "Identity", "--input", "y"});
        client.Run({"node", "mk", "nodes/c.pbtxt", "NoOp", "--input", "^z"});
        const std::string order = "nodes/c.pbtxt\nnodes/z.pbtxt\nnodes/y.pbtxt\n";
        DOCTEST_CHECK(client.Run({"node", "rm", "-r", "-n", "nodes/y.pbtxt"}).out == order);
        DOCTEST_CHECK(client.mount().Has("/nodes/c.pbtxt"));
        DOCTEST_CHECK(client.Run({"node", "rm", "-r", "nodes/y.pbtxt"}).code == 0);
        DOCTEST_CHECK(client.mount().Names("/nodes") == "w.pbtxt x.pbtxt");
    }

}
