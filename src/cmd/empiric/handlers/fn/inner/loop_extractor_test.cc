#include <stdexcept>
#include <string>

#include "cmd/empiric/handlers/fn/inner/functionalizer.h"
#include "cmd/empiric/handlers/fn/inner/loop_extractor.h"
#include "cmd/empiric/handlers/fn/inner/scope_extractor.h"
#include "cmd/empiric/inner/attr/body_builder.h"
#include "cmd/empiric/inner/attr/op_def_reader.h"
#include "cmd/empiric/inner/graph/part_extractor.h"
#include "cmd/empiric/unit_client.h"
#include "inner/definition/completer.h"
#include "inner/definition/function_editor.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "inner/definition/validator.h"
#include "inner/op/registry.h"
#include "unit.h"

namespace empiric::cmd::empiric::handlers::fn {

    // The graph `text` with the loop of `scope` made into a While of the body Loop
    // and the condition `cond`; or "error: " and why not.
    static std::string Extracted(
        const std::string& text,
        const std::string& scope,
        const std::string& cond,
        const std::string& call
    ) {
        const ::empiric::inner::op::Registry registry;
        const inner::attr::OpDefReader op_defs(registry);
        const inner::attr::BodyBuilder bodies(op_defs);
        const inner::graph::PartExtractor parts;
        const ::empiric::inner::definition::Completer completer;
        const ::empiric::inner::definition::Validator validator;
        const ::empiric::inner::definition::FunctionEditor functions(validator);
        const ScopeExtractor scopes(bodies, parts, completer);
        const Functionalizer functionalizer;
        const LoopExtractor
            loops(scopes, validator, functions, registry, functionalizer, parts, completer);
        try {
            return ::empiric::inner::definition::TextFormatter().Graph(
                loops
                    .Extract(
                        ::empiric::inner::definition::TextParser().Graph(text),
                        scope,
                        "Loop",
                        cond,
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

    // What is broken elsewhere does not matter.
    DOCTEST_TEST_CASE("LoopExtractor: a While, with an If of the cond in the loop") {
        const std::string text = Extracted(
            empiricd::UnitMount::Data("loop.pbtxt") +
                "node { name: \"bad\" op: \"Neg\" input: \"gone\" }",
            "loop",
            "Loop_cond",
            "loop"
        );
        UnitClient client(text);
        empiricd::UnitMount& mount = client.mount();
        DOCTEST_CHECK(client.Run({"check"}).out == "nodes/bad.pbtxt: no node gone\n");
        DOCTEST_CHECK_FALSE(mount.Has("/nodes/loop"));
        DOCTEST_CHECK(Contains(
            mount.Get("/nodes/loop.pbtxt"),
            "op: \"While\"\n  input: \"i0\"\n  input: \"one\"\n  input: \"n\"\n  input: \"x\"\n"
        ));
        DOCTEST_CHECK(Contains(mount.Get("/nodes/y.pbtxt"), "input: \"loop:1\"\n"));
        DOCTEST_CHECK(
            mount.Names("/library") == "Loop Loop_cond Loop_if_else_branch_0 Loop_if_then_branch_0"
        );
        DOCTEST_CHECK(
            client.Run({"fn", "show", "--field", "signature", "library/Loop", "library/Loop_cond"})
                .out ==
            "(i0: int32, one: float, n: int32, x: float) -> "
            "i0: int32, one: float, n: int32, x: float\n"
            "(i0: int32, one: float, n: int32, x: float) -> cond: bool\n"
        );
        DOCTEST_CHECK(mount.Names("/library/Loop_cond/nodes") == "Less.pbtxt");
        DOCTEST_CHECK(Contains(
            mount.Get("/library/Loop_cond/nodes/Less.pbtxt"),
            "input: \"i0\"\n  input: \"n\"\n"
        ));
    }

    // Not in that of the names: v10 comes after v9, not after v1.
    DOCTEST_TEST_CASE("LoopExtractor: the variables keep their order") {
        const std::string text =
            Extracted(empiricd::UnitMount::Data("loop-many.pbtxt"), "loop", "Loop_cond", "loop");
        UnitClient client(text);
        DOCTEST_CHECK(client.Run({"check"}).out.empty());
        std::string inputs;
        for (int i = 0; i <= 10; ++i) {
            inputs += "  input: \"v" + std::to_string(i) + "\"\n";
        }
        DOCTEST_CHECK(
            Contains(client.mount().Get("/nodes/loop.pbtxt"), inputs + "  input: \"x\"\n")
        );
        DOCTEST_CHECK(Contains(client.mount().Get("/nodes/out10.pbtxt"), "input: \"loop:10\"\n"));
        DOCTEST_CHECK(Contains(
            client.Run({"fn", "show", "--field", "signature", "library/Loop"}).out,
            "v9: float, v10: float, x: float) -> v0: float, v1: float"
        ));
    }

    DOCTEST_TEST_CASE("LoopExtractor: what is refused") {
        const std::string loop = empiricd::UnitMount::Data("loop.pbtxt");
        DOCTEST_CHECK(Contains(Extracted(loop, "y", "C", "z"), "no loop in y"));
        DOCTEST_CHECK(Contains(Extracted(loop, "loop", "C", "y"), "a node y exists"));
        DOCTEST_CHECK(
            Contains(Extracted(loop, "loop", "LoopCond", "loop"), "LoopCond is an op of TensorFlow")
        );
    }

}
