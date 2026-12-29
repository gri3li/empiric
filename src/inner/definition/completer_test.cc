#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <stdexcept>
#include <string>
#include <vector>

#include "inner/definition/checked.h"
#include "inner/definition/completer.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "tensorflow/core/framework/function.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/op.h"
#include "unit.h"

namespace empiric::inner::definition {

    using Nodes = google::protobuf::RepeatedPtrField<tensorflow::NodeDef>;

    // The attributes of the node `name`, of the graph or of the body of its first
    // function, once the graph of `text` is completed: N=2 T=DT_FLOAT.
    static std::string Attrs(const std::string& text, const std::string& name) {
        tensorflow::GraphDef def = TextParser().Graph(text);
        Completer().Complete(def);
        const auto of = [&name](const Nodes& nodes) {
            return std::find_if(nodes.begin(), nodes.end(), [&name](const auto& node) {
                return node.name() == name;
            });
        };
        const Nodes* nodes = &def.node();
        if (of(*nodes) == nodes->end()) {
            nodes = &def.library().function(0).node_def();
        }
        const auto node = of(*nodes);
        DOCTEST_REQUIRE(node != nodes->end());
        std::string attrs;
        std::vector<std::string> keys;
        for (const auto& [key, value] : node->attr()) {
            keys.push_back(key);
        }
        std::sort(keys.begin(), keys.end());
        for (const std::string& key : keys) {
            const tensorflow::AttrValue& value = node->attr().at(key);
            attrs += (attrs.empty() ? "" : " ") + key + "=";
            if (value.has_list()) {
                for (const int type : value.list().type()) {
                    attrs += tensorflow::DataType_Name(type) + ",";
                }
            } else {
                attrs += value.value_case() == tensorflow::AttrValue::kI
                    ? std::to_string(value.i())
                    : tensorflow::DataType_Name(value.type());
            }
        }

        return attrs;
    }

    static const std::string kInputs = R"(
        node { name: "f" op: "Placeholder" attr { key: "dtype" value { type: DT_FLOAT } } }
        node { name: "i" op: "Placeholder" attr { key: "dtype" value { type: DT_INT32 } } }
    )";

    DOCTEST_TEST_CASE("Completer: a type and a count of the inputs") {
        DOCTEST_CHECK(
            Attrs(kInputs + R"(node { name: "n" op: "Mul" input: "f" input: "f" })", "n") ==
            "T=DT_FLOAT"
        );
        DOCTEST_CHECK(
            Attrs(
                kInputs + R"(node { name: "n" op: "AddN" input: "f" input: "f" input: "^i" })",
                "n"
            ) == "N=2 T=DT_FLOAT"
        );
        DOCTEST_CHECK(
            Attrs(kInputs + R"(node { name: "n" op: "IdentityN" input: "f" input: "i" })", "n") ==
            "T=DT_FLOAT,DT_INT32,"
        );
        // The first input with a type tells it.
        DOCTEST_CHECK(
            Attrs(kInputs + R"(node { name: "n" op: "Mul" input: "gone" input: "i" })", "n") ==
            "T=DT_INT32"
        );
    }

    DOCTEST_TEST_CASE("Completer: a chain, in any order of its nodes") {
        DOCTEST_CHECK(
            Attrs(
                R"(
            node { name: "c" op: "Neg" input: "b" }
            node { name: "b" op: "Neg" input: "a" }
            node { name: "a" op: "Neg" input: "f" }
        )" + kInputs,
                "c"
            ) == "T=DT_FLOAT"
        );
    }

    DOCTEST_TEST_CASE("Completer: an output by its number") {
        const std::string list = kInputs +
            R"(node { name: "l" op: "IdentityN" input: "f" input: "i" })";
        DOCTEST_CHECK(
            Attrs(list + R"(node { name: "n" op: "Neg" input: "l:1" })", "n") == "T=DT_INT32"
        );
        DOCTEST_CHECK(
            Attrs(list + R"(node { name: "n" op: "Neg" input: "l" })", "n") == "T=DT_FLOAT"
        );
        DOCTEST_CHECK(Attrs(list + R"(node { name: "n" op: "Neg" input: "l:2" })", "n").empty());
        DOCTEST_CHECK(Attrs(list + R"(node { name: "n" op: "Neg" input: "l:x" })", "n").empty());
        // SparseSplit gives two indices, int64, then two values of T, then two shapes.
        const std::string split = kInputs + R"(
            node { name: "s" op: "SparseSplit" input: "gone" input: "gone" input: "f" input: "gone"
                   attr { key: "num_split" value { i: 2 } } }
        )";
        DOCTEST_CHECK(
            Attrs(split + R"(node { name: "n" op: "Neg" input: "s:1" })", "n") == "T=DT_INT64"
        );
        DOCTEST_CHECK(
            Attrs(split + R"(node { name: "n" op: "Neg" input: "s:2" })", "n") == "T=DT_FLOAT"
        );
        DOCTEST_CHECK(
            Attrs(split + R"(node { name: "n" op: "Neg" input: "s:4" })", "n") == "T=DT_INT64"
        );
        // The indices of TopKV2 are int32 by default, its values of T.
        const std::string top = kInputs +
            R"(node { name: "t" op: "TopKV2" input: "f" input: "i" })";
        DOCTEST_CHECK(
            Attrs(top + R"(node { name: "n" op: "Neg" input: "t:1" })", "n") == "T=DT_INT32"
        );
    }

    DOCTEST_TEST_CASE("Completer: a reference is of its type") {
        DOCTEST_CHECK(
            Attrs(
                R"(
            node { name: "v" op: "VariableV2" attr { key: "dtype" value { type: DT_FLOAT } } }
            node { name: "n" op: "Neg" input: "v" }
        )",
                "n"
            ) == "T=DT_FLOAT"
        );
    }

    DOCTEST_TEST_CASE("Completer: an attribute that is there stays, a wrong one too") {
        DOCTEST_CHECK(
            Attrs(
                kInputs + R"(
            node { name: "n" op: "Mul" input: "f" input: "f" attr { key: "T" value { type: DT_INT64 } } }
        )",
                "n"
            ) == "T=DT_INT64"
        );
        DOCTEST_CHECK(
            Attrs(
                kInputs + R"(
            node { name: "n" op: "AddN" input: "f" input: "f" attr { key: "N" value { i: 5 } } }
        )",
                "n"
            ) == "N=5"
        );
    }

    DOCTEST_TEST_CASE("Completer: what cannot be told is left") {
        DOCTEST_CHECK(Attrs(R"(node { name: "n" op: "Neg" input: "gone" })", "n").empty());
        DOCTEST_CHECK(
            Attrs(kInputs + R"(node { name: "n" op: "NoSuchOp" input: "f" })", "n").empty()
        );
        DOCTEST_CHECK(Attrs(
                          kInputs + R"(
            node { name: "u" op: "NoSuchOp" input: "f" } node { name: "n" op: "Neg" input: "u" }
        )",
                          "n"
        )
                          .empty());
        // Of a list of types, one that is not known.
        DOCTEST_CHECK(
            Attrs(kInputs + R"(node { name: "n" op: "IdentityN" input: "f" input: "gone" })", "n")
                .empty()
        );
    }

    DOCTEST_TEST_CASE("Completer: the body of a function, and a call of it") {
        const std::string function = R"(
            library { function {
                signature {
                    name: "F"
                    input_arg { name: "x" type: DT_FLOAT }
                    output_arg { name: "y" type: DT_INT32 }
                }
                node_def { name: "l" op: "IdentityN" input: "x" input: "x" }
                node_def { name: "n" op: "Neg" input: "l:output:1" }
                ret { key: "y" value: "n:y:0" }
            } }
        )";
        DOCTEST_CHECK(Attrs(function, "l") == "T=DT_FLOAT,DT_FLOAT,");
        DOCTEST_CHECK(Attrs(function, "n") == "T=DT_FLOAT");
        DOCTEST_CHECK(
            Attrs(
                function + kInputs + R"(
            node { name: "call" op: "F" input: "f" } node { name: "after" op: "Neg" input: "call" }
        )",
                "after"
            ) == "T=DT_INT32"
        );
    }

    // Removes the attributes that the inputs tell; how many.
    static int Cut(Nodes& nodes, const tensorflow::FunctionLibraryDefinition& ops) {
        int cut = 0;
        for (tensorflow::NodeDef& node : nodes) {
            const tensorflow::OpDef* op = nullptr;
            if (!ops.LookUpOpDef(node.op(), &op).ok()) {
                continue;
            }
            for (const auto& arg : op->input_arg()) {
                for (const std::string& attr :
                     {arg.type_attr(), arg.number_attr(), arg.type_list_attr()}) {
                    cut += static_cast<int>(node.mutable_attr()->erase(attr));
                }
            }
        }

        return cut;
    }

    // Whole graphs, with loops, functions and resources: each that TensorFlow
    // accepts gets back what is cut from it, in either order of its nodes.
    DOCTEST_TEST_CASE("Completer: the graphs of tests/data/ get the same attributes back") {
        int graphs = 0;
        int cuts = 0;
        for (const auto& file : std::filesystem::directory_iterator("tests/data")) {
            if (file.path().extension() != ".pbtxt") {
                continue;
            }
            const std::string path = file.path().string();
            DOCTEST_CAPTURE(path);
            std::ifstream in(path);
            tensorflow::GraphDef whole;
            try {
                whole = TextParser().Graph({std::istreambuf_iterator<char>(in), {}});
                const Checked checked(whole);
            } catch (const std::exception&) {
                continue; // broken on purpose, or of an op TensorFlow has not got
            }
            ++graphs;
            tensorflow::GraphDef cut = whole;
            const tensorflow::FunctionLibraryDefinition ops(
                tensorflow::OpRegistry::Global(),
                whole.library()
            );
            cuts += Cut(*cut.mutable_node(), ops);
            if (cut.has_library()) {
                for (auto& function : *cut.mutable_library()->mutable_function()) {
                    cuts += Cut(*function.mutable_node_def(), ops);
                }
            }
            tensorflow::GraphDef reversed = cut;
            std::reverse(reversed.mutable_node()->begin(), reversed.mutable_node()->end());
            Completer().Complete(whole);
            Completer().Complete(cut);
            Completer().Complete(reversed);
            std::reverse(reversed.mutable_node()->begin(), reversed.mutable_node()->end());
            const TextFormatter formatter;
            DOCTEST_CHECK(formatter.Graph(cut) == formatter.Graph(whole));
            DOCTEST_CHECK(formatter.Graph(reversed) == formatter.Graph(whole));
        }
        DOCTEST_CHECK(graphs >= 9);
        DOCTEST_CHECK(cuts > 0);
    }

}
