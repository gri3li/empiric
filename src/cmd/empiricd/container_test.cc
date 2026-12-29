#include <stdexcept>
#include <string>

#include "cmd/empiricd/container.h"
#include "cmd/empiricd/unit_mount.h"
#include "unit.h"

namespace empiric::cmd::empiricd {

    // The error of a mount of the graph `text`, from the name of its file on.
    static std::string Refused(const std::string& text, const std::string& name) {
        try {
            const UnitMount mount(text, name);
        } catch (const std::runtime_error& error) {
            const std::string what = error.what();

            return what.substr(what.find("/" + name) + 1);
        }

        return "no error";
    }

    DOCTEST_TEST_CASE("Container: a file that is not a graph is refused, with why") {
        DOCTEST_CHECK(Refused("not a graph", "bad.pb")
                          .starts_with("bad.pb: not a GraphDef in the binary format"));
        DOCTEST_CHECK(
            Refused("node {\n  nam: \"x\"\n}\n", "bad.pbtxt") ==
            "bad.pbtxt:2:6: Message type \"tensorflow.NodeDef\" has no field named \"nam\"."
        );
        DOCTEST_CHECK(
            Refused(
                "node { name: \"x\" op: \"NoOp\" }\nnode { name: \"x\" op: \"NoOp\" }",
                "two.pbtxt"
            ) == "two.pbtxt: two nodes x"
        );
    }

    DOCTEST_TEST_CASE("Container: a graph TensorFlow does not accept is mounted") {
        UnitMount mount(R"(node { name: "n" op: "NoSuchOp" input: "gone" })");
        DOCTEST_CHECK(mount.Names("/nodes") == "n.pbtxt");
    }

}
