#include <cerrno>
#include <string>
#include <sys/stat.h>

#include "cmd/empiricd/inner/files/tree_builder.h"
#include "cmd/empiricd/unit_mount.h"
#include "inner/definition/text_parser.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "unit.h"

namespace empiric::cmd::empiricd {

    DOCTEST_TEST_CASE("TreeBuilder: the directories") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        DOCTEST_CHECK(mount.Names("/") == ".empiric library nodes resources");
        DOCTEST_CHECK(mount.Names("/.empiric") == "graph.pb logdir ops server");
        DOCTEST_CHECK(mount.Names("/nodes") == "x.pbtxt y.pbtxt");
        DOCTEST_CHECK(mount.Names("/library") == "SquareOf");
        DOCTEST_CHECK(mount.Names("/library/SquareOf") == "function.pbtxt nodes");
        DOCTEST_CHECK(mount.Names("/library/SquareOf/nodes") == "mul.pbtxt");
        DOCTEST_CHECK(mount.Get("/.empiric/server") == "grpc://127.0.0.1:1561\n");
    }

    DOCTEST_TEST_CASE("TreeBuilder: a scope is beside a node of its name") {
        UnitMount mount(UnitMount::Data("scopes.pbtxt"));
        DOCTEST_CHECK(mount.Names("/nodes") == "layer layer.pbtxt x.pbtxt");
        DOCTEST_CHECK(mount.Names("/nodes/layer") == "c.pbtxt mul.pbtxt");
    }

    DOCTEST_TEST_CASE("TreeBuilder: what is not in the graph or the layout is not there") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        for (const std::string path :
             {"/nope",
              "/nodes/x",
              "/nodes/nope.pbtxt",
              "/library/nope",
              "/library/nope/function.pbtxt",
              "/library/SquareOf/f.pbtxt",
              "/library/SquareOf/nodes/nope.pbtxt",
              "/resources/x",
              "/.empiric/nope"}) {
            DOCTEST_CAPTURE(path);
            DOCTEST_CHECK_FALSE(mount.Has(path));
            DOCTEST_CHECK(mount.Get(path) == "none");
        }
    }

    // A message is on one line if it fits in 80 columns.
    DOCTEST_TEST_CASE("TreeBuilder: the text of a node") {
        UnitMount mount(UnitMount::Data("mul.pbtxt"));
        DOCTEST_CHECK(mount.Get("/nodes/w.pbtxt") == R"(#!/usr/bin/env -S empiric node run

node {
  name: "w"
  op: "Const"
  attr { key: "dtype" value { type: DT_FLOAT } }
  attr {
    key: "value"
    value { tensor { dtype: DT_FLOAT tensor_shape { } float_val: 2 } }
  }
}
)");
        DOCTEST_CHECK(mount.Stat("/nodes/w.pbtxt").st_mode == (S_IFREG | 0755));
        DOCTEST_CHECK(
            mount.Stat("/nodes/w.pbtxt").st_size ==
            static_cast<off_t>(mount.Get("/nodes/w.pbtxt").size())
        );
        // All of them together are a graph.
        const tensorflow::GraphDef graph = ::empiric::inner::definition::TextParser().Graph(
            mount.Get("/nodes/w.pbtxt") + mount.Get("/nodes/x.pbtxt")
        );
        DOCTEST_CHECK(graph.node_size() == 2);
    }

    DOCTEST_TEST_CASE("TreeBuilder: a function is without its body, whose nodes do not run") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        const std::string function = mount.Get("/library/SquareOf/function.pbtxt");
        DOCTEST_CHECK(function.find("ret { key: \"y\" value: \"mul:z:0\" }") != std::string::npos);
        DOCTEST_CHECK(function.find("node_def") == std::string::npos);
        DOCTEST_CHECK(mount.Get("/library/SquareOf/nodes/mul.pbtxt").starts_with("node {\n"));
        DOCTEST_CHECK(mount.Stat("/library/SquareOf/nodes/mul.pbtxt").st_mode == (S_IFREG | 0644));
    }

    DOCTEST_TEST_CASE("TreeBuilder: graph.pb is the whole graph as it is now, read-only") {
        UnitMount mount(UnitMount::Data("square.pbtxt"));
        DOCTEST_CHECK(mount.Put("/nodes/n.pbtxt", "op: \"Neg\" input: \"y\"") == 0);
        DOCTEST_CHECK(
            mount.Put("/library/SquareOf/nodes/m.pbtxt", "op: \"Neg\" input: \"x\"") == 0
        );
        tensorflow::GraphDef graph;
        DOCTEST_REQUIRE(graph.ParseFromString(mount.Get("/.empiric/graph.pb")));
        DOCTEST_CHECK(graph.node_size() == 3);
        DOCTEST_CHECK(graph.library().function(0).node_def_size() == 2);
        DOCTEST_CHECK(mount.Put("/.empiric/graph.pb", "x") == EROFS);
        DOCTEST_CHECK(mount.Remove("/.empiric/graph.pb") == EPERM);
    }

}
