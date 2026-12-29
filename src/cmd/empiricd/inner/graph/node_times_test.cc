#include <optional>
#include <string>

#include "cmd/empiricd/inner/graph/node_times.h"
#include "inner/definition/text_parser.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "unit.h"

namespace empiric::cmd::empiricd::inner::graph {

    static tensorflow::GraphDef Graph(const std::string& text) {
        return ::empiric::inner::definition::TextParser().Graph(text);
    }

    // The graph with the node a, another one, and a function f with a node a.
    static tensorflow::GraphDef Whole(
        const std::string& node,
        const std::string& op,
        const std::string& body_op
    ) {
        return Graph(
            "node { name: \"a\" op: \"NoOp\" } node { name: \"" + node + "\" op: \"" + op +
            "\" } library { function { signature { name: \"f\" } node_def { name: \"a\" op: \"" +
            body_op + "\" } } }"
        );
    }

    DOCTEST_TEST_CASE("NodeTimes: only what changes gets a time") {
        NodeTimes times;
        const tensorflow::GraphDef before = Whole("b", "NoOp", "NoOp");
        times.Update(before, Whole("b", "Abort", "NoOp"), 5);
        DOCTEST_CHECK(times.Find("b", "") == 5);
        DOCTEST_CHECK_FALSE(times.Find("a", ""));
        DOCTEST_CHECK_FALSE(times.Find("a", "f"));
    }

    DOCTEST_TEST_CASE("NodeTimes: the others keep theirs") {
        NodeTimes times;
        times.Set("a", "", 1);
        times.Set("b", "", 2);
        times.Set("a", "f", 3);
        times.Update(Whole("b", "NoOp", "NoOp"), Whole("b", "Abort", "NoOp"), 8);
        DOCTEST_CHECK(times.Find("a", "") == 1);
        DOCTEST_CHECK(times.Find("b", "") == 8);
        DOCTEST_CHECK(times.Find("a", "f") == 3); // of the body, not the a of the graph
        times.Update(Whole("b", "NoOp", "NoOp"), Whole("b", "NoOp", "Abort"), 9);
        DOCTEST_CHECK(times.Find("a", "") == 1);
        DOCTEST_CHECK(times.Find("b", "") == 8);
        DOCTEST_CHECK(times.Find("a", "f") == 9);
    }

    DOCTEST_TEST_CASE("NodeTimes: a renamed node is new, a removed one is forgotten") {
        NodeTimes times;
        times.Set("b", "", 2);
        const tensorflow::GraphDef before = Whole("b", "NoOp", "NoOp");
        const tensorflow::GraphDef renamed = Whole("c", "NoOp", "NoOp");
        times.Update(before, renamed, 9);
        DOCTEST_CHECK_FALSE(times.Find("b", ""));
        DOCTEST_CHECK(times.Find("c", "") == 9);
        times.Update(renamed, Graph("node { name: \"a\" op: \"NoOp\" }"), 10);
        DOCTEST_CHECK_FALSE(times.Find("c", ""));
        DOCTEST_CHECK_FALSE(times.Find("a", "f"));
    }

}
