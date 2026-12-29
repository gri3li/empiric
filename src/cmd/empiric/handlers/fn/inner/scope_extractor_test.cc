#include <stdexcept>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/fn/inner/scope_extractor.h"
#include "cmd/empiric/inner/attr/body_builder.h"
#include "cmd/empiric/inner/attr/op_def_reader.h"
#include "cmd/empiric/inner/graph/part_extractor.h"
#include "cmd/empiric/unit_client.h"
#include "inner/definition/completer.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "inner/op/registry.h"
#include "unit.h"

namespace empiric::cmd::empiric::handlers::fn {

    // y takes the scope layer, `more` is of the graph too.
    static std::string Layer(const std::string& more) {
        return R"(
            node { name: "x" op: "Placeholder" attr { key: "dtype" value { type: DT_FLOAT } } }
            node { name: "layer/m" op: "Mul" input: "x" input: "x" }
            node { name: "layer/n" op: "Neg" input: "layer/m" }
            node { name: "y" op: "Neg" input: "layer/n" }
        )" + more;
    }

    // The text of the graph `text` with the scope `scope` made into the function
    // Made, called by `call`; or "error: " and why not.
    static std::string Extracted(
        const std::string& text,
        const std::string& scope,
        const std::string& call
    ) {
        const ::empiric::inner::op::Registry registry;
        const inner::attr::OpDefReader op_defs(registry);
        const inner::attr::BodyBuilder bodies(op_defs);
        const inner::graph::PartExtractor parts;
        const ::empiric::inner::definition::Completer completer;
        try {
            return ::empiric::inner::definition::TextFormatter().Graph(
                ScopeExtractor(bodies, parts, completer)
                    .Extract(
                        ::empiric::inner::definition::TextParser().Graph(text),
                        scope,
                        "Made",
                        call
                    )
                    .def
            );
        } catch (const std::runtime_error& error) {
            return std::string("error: ") + error.what();
        }
    }

    static bool Contains(const std::string& text, const std::string& part) {
        return text.find(part) != std::string::npos;
    }

    DOCTEST_TEST_CASE("ScopeExtractor: a call in the place of the nodes") {
        const std::string text = Extracted(
            Layer(R"(
                node { name: "layer/v" op: "VariableV2" attr { key: "dtype" value { type: DT_FLOAT } }
                       attr { key: "shape" value { shape { } } } }
                node { name: "after" op: "NoOp" input: "^layer/m" }
            )"),
            "layer",
            "layer"
        );
        DOCTEST_CAPTURE(text);
        UnitClient client(text);
        empiricd::UnitMount& mount = client.mount();
        DOCTEST_CHECK(client.Run({"check"}).out.empty());
        DOCTEST_CHECK(
            client.Run({"fn", "show", "--field", "name,signature,callers", "library/Made"}).out ==
            "Made\t(x: float) -> n: float\t1\n"
        );
        DOCTEST_CHECK(mount.Names("/library/Made/nodes") == "m.pbtxt n.pbtxt");
        DOCTEST_CHECK(Contains(mount.Get("/nodes/layer.pbtxt"), "op: \"Made\"\n  input: \"x\"\n"));
        DOCTEST_CHECK(Contains(mount.Get("/nodes/y.pbtxt"), "input: \"layer\"\n"));
        DOCTEST_CHECK(Contains(mount.Get("/nodes/after.pbtxt"), "input: \"^layer\"\n"));
        // A function holds no variable.
        DOCTEST_CHECK(mount.Names("/nodes/layer") == "v.pbtxt");
    }

    DOCTEST_TEST_CASE("ScopeExtractor: only the scope has to be right") {
        const std::string text = Extracted(
            Layer("node { name: \"bad\" op: \"Neg\" input: \"gone\" }"),
            "layer",
            "layer"
        );
        DOCTEST_CHECK(Contains(text, "op: \"Made\""));
        DOCTEST_CHECK(Contains(text, "input: \"gone\""));
        const std::string error = Extracted(
            Layer("node { name: \"layer/bad\" op: \"Neg\" input: \"gone\" }"),
            "layer",
            "layer"
        );
        DOCTEST_CHECK(error.starts_with("error: "));
        DOCTEST_CHECK(Contains(error, "gone"));
    }

    DOCTEST_TEST_CASE("ScopeExtractor: what cannot be a function") {
        DOCTEST_CHECK(Contains(
            Extracted(
                Layer(R"(
                    node { name: "mid" op: "Neg" input: "layer/n" }
                    node { name: "layer/last" op: "Neg" input: "mid" }
                )"),
                "layer",
                "layer"
            ),
            "mid is between nodes of layer"
        ));
        DOCTEST_CHECK(Contains(
            Extracted(
                "node { name: \"s/x\" op: \"Placeholder\" attr { key: \"dtype\" value { type: "
                "DT_FLOAT } } }",
                "s",
                "s"
            ),
            "no node of s to move into a function: a function holds none of its nodes, such as s/x"
        ));
        DOCTEST_CHECK(Contains(Extracted(Layer(""), "layer", "y"), "a node y exists"));
    }

    // The edge from a NextIteration to its Merge goes to the next iteration.
    DOCTEST_TEST_CASE("ScopeExtractor: a scope in the body of a loop is no cycle") {
        std::string text = empiricd::UnitMount::Data("loop.pbtxt");
        {
            UnitClient client(text);
            client.Run(
                {"node", "mk", "-m", "nodes/loop/body/neg.pbtxt", "Neg", "-i", "loop/Identity_1"}
            );
            client.Run({"node", "mk", "nodes/loop/body/twice.pbtxt", "Neg", "-i", "loop/body/neg"});
            client.Run(
                {"node", "ch", "nodes/loop/NextIteration_1.pbtxt", "--input", "0=loop/body/twice"}
            );
            text = Extracted(client.mount().File(), "loop/body", "loop/body");
        }
        DOCTEST_CAPTURE(text);
        UnitClient after(text);
        DOCTEST_CHECK(after.Run({"check"}).out.empty());
        DOCTEST_CHECK(Contains(
            after.mount().Get("/nodes/loop/NextIteration_1.pbtxt"),
            "input: \"loop/body\"\n"
        ));
    }

}
