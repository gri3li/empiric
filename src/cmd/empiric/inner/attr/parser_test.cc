#include <stdexcept>
#include <string>

#include "cmd/empiric/inner/attr/parser.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "inner/tensor/parser.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"
#include "unit.h"

namespace empiric::cmd::empiric::inner::attr {

    // The value of an attribute of `type` from `text`, as text; the error, after
    // "error: ", if there is one. `dtype` is the attribute dtype of the node.
    static std::string Value(
        const std::string& type,
        const std::string& text,
        tensorflow::DataType dtype = tensorflow::DT_INVALID
    ) {
        const ::empiric::inner::tensor::Parser tensors;
        const ::empiric::inner::definition::TextParser texts;
        const Parser parser(tensors, texts);
        tensorflow::OpDef::AttrDef attr;
        attr.set_type(type);
        tensorflow::NodeDef node;
        if (dtype != tensorflow::DT_INVALID) {
            (*node.mutable_attr())["dtype"].set_type(dtype);
        }
        try {
            return ::empiric::inner::definition::TextFormatter().Message(
                parser.Parse(attr, text, node)
            );
        } catch (const std::invalid_argument& error) {
            return std::string("error: ") + error.what();
        }
    }

    // The value that the text format of protobuf writes as `text`, as Value() gives it.
    static std::string Of(const std::string& text) {
        return ::empiric::inner::definition::TextFormatter().Message(
            ::empiric::inner::definition::TextParser()
                .Node("attr { key: \"a\" value { " + text + " } }")
                .attr()
                .at("a")
        );
    }

    DOCTEST_TEST_CASE("attr::Parser: one value") {
        DOCTEST_CHECK(Value("type", "float") == Of("type: DT_FLOAT"));
        DOCTEST_CHECK(Value("type", "DT_INT64") == Of("type: DT_INT64"));
        DOCTEST_CHECK(Value("type", "floot") == "error: not a type: floot");
        DOCTEST_CHECK(Value("type", "DT_INVALID") == "error: not a type: DT_INVALID");
        DOCTEST_CHECK(Value("int", "-2") == Of("i: -2"));
        DOCTEST_CHECK(Value("int", "9223372036854775807") == Of("i: 9223372036854775807"));
        DOCTEST_CHECK(Value("float", "0.5") == Of("f: 0.5"));
        DOCTEST_CHECK(Value("float", "2") == Of("f: 2"));
        DOCTEST_CHECK(Value("bool", "true") == Of("b: true"));
        DOCTEST_CHECK(Value("bool", "0") == Of("b: false"));
        DOCTEST_CHECK(Value("string", "[as it is], \"all\"") == Of(R"(s: "[as it is], \"all\"")"));
        DOCTEST_CHECK(Value("string", "") == Of("s: \"\""));
        DOCTEST_CHECK(Value("func", "Double") == Of("func { name: \"Double\" }"));
    }

    DOCTEST_TEST_CASE("attr::Parser: a value that is not of the type") {
        for (const std::string text : {"", "x", "1.5", "2x", "9223372036854775808"}) {
            DOCTEST_CAPTURE(text);
            DOCTEST_CHECK(Value("int", text) == "error: not an integer: " + text);
        }
        DOCTEST_CHECK(Value("float", "") == "error: not a number: ");
        DOCTEST_CHECK(Value("float", "1.5x") == "error: not a number: 1.5x");
        DOCTEST_CHECK(Value("bool", "yes") == "error: not a bool: yes");
        DOCTEST_CHECK(
            Value("func", "") == "error: not the name of a function: '', such as f=Double"
        );
        DOCTEST_CHECK(
            Value("func", "a b") == "error: not the name of a function: 'a b', such as f=Double"
        );
        DOCTEST_CHECK(Value("nope", "1") == "error: a nope is given in braces: '{ ... }'");
    }

    DOCTEST_TEST_CASE("attr::Parser: a shape") {
        DOCTEST_CHECK(Value("shape", "[2 3]") == Of("shape { dim { size: 2 } dim { size: 3 } }"));
        DOCTEST_CHECK(Value("shape", "2,3") == Of("shape { dim { size: 2 } dim { size: 3 } }"));
        DOCTEST_CHECK(
            Value("shape", "[? -1]") == Of("shape { dim { size: -1 } dim { size: -1 } }")
        );
        DOCTEST_CHECK(Value("shape", "[]") == Of("shape { }"));
        DOCTEST_CHECK(Value("shape", "?") == Of("shape { unknown_rank: true }"));
        DOCTEST_CHECK(Value("shape", "[2 3") == "error: no ] in [2 3");
        DOCTEST_CHECK(Value("shape", "[2 x]") == "error: not an integer: x");
    }

    DOCTEST_TEST_CASE("attr::Parser: a list") {
        DOCTEST_CHECK(Value("list(int)", "[1 2]") == Of("list { i: 1 i: 2 }"));
        DOCTEST_CHECK(Value("list(int)", " [1, 2] ") == Of("list { i: 1 i: 2 }"));
        DOCTEST_CHECK(Value("list(int)", "1,2") == Of("list { i: 1 i: 2 }"));
        DOCTEST_CHECK(Value("list(int)", "[]") == Of("list { }"));
        DOCTEST_CHECK(
            Value("list(type)", "[float int32]") == Of("list { type: DT_FLOAT type: DT_INT32 }")
        );
        DOCTEST_CHECK(Value("list(float)", "[0.5 1]") == Of("list { f: 0.5 f: 1 }"));
        DOCTEST_CHECK(Value("list(bool)", "true,false") == Of("list { b: true b: false }"));
        DOCTEST_CHECK(Value("list(string)", "[a b]") == Of("list { s: \"a\" s: \"b\" }"));
        DOCTEST_CHECK(
            Value("list(func)", "[f g]") == Of("list { func { name: \"f\" } func { name: \"g\" } }")
        );
        DOCTEST_CHECK(Value("list(int)", "[1 x]") == "error: not an integer: x");
        DOCTEST_CHECK(Value("list(int)", "[1 2") == "error: no ] in [1 2");
        DOCTEST_CHECK(
            Value("list(tensor)", "[1]") ==
            "error: a list(tensor) is given in braces: '{ list { ... } }'"
        );
    }

    DOCTEST_TEST_CASE("attr::Parser: a list of shapes") {
        DOCTEST_CHECK(Value("list(shape)", "[]") == Of("list { }"));
        DOCTEST_CHECK(Value("list(shape)", "[[]]") == Of("list { shape { } }"));
        DOCTEST_CHECK(
            Value("list(shape)", "[[? 2], ?]") ==
            Of("list { shape { dim { size: -1 } dim { size: 2 } } shape { unknown_rank: true } }")
        );
        DOCTEST_CHECK(
            Value("list(shape)", "[2]") == "error: not a shape in brackets nor ? at '2]' of [2]"
        );
        DOCTEST_CHECK(
            Value("list(shape)", "?") == "error: not shapes in brackets, such as [[] [2 3]]: ?"
        );
        DOCTEST_CHECK(
            Value("list(shape)", "") == "error: not shapes in brackets, such as [[] [2 3]]: "
        );
        // The bracket of the shape is the one of the list.
        DOCTEST_CHECK(Value("list(shape)", "[[2 3]") == "error: no ] of a shape in [[2 3]");
    }

    DOCTEST_TEST_CASE("attr::Parser: a tensor of no dtype has a guessed one") {
        DOCTEST_CHECK(
            Value("tensor", "[1 2]") ==
            Of("tensor { dtype: DT_INT32 tensor_shape { dim { size: 2 } } int_val: 1 int_val: 2 }")
        );
        DOCTEST_CHECK(Value("tensor", "5") == Of("tensor { dtype: DT_INT32 int_val: 5 }"));
        DOCTEST_CHECK(Value("tensor", "1.5") == Of("tensor { dtype: DT_FLOAT float_val: 1.5 }"));
        DOCTEST_CHECK(Value("tensor", "1e3") == Of("tensor { dtype: DT_FLOAT float_val: 1000 }"));
        DOCTEST_CHECK(Value("tensor", "inf") == Of("tensor { dtype: DT_FLOAT float_val: inf }"));
        DOCTEST_CHECK(Value("tensor", "true") == Of("tensor { dtype: DT_BOOL bool_val: true }"));
        DOCTEST_CHECK(
            Value("tensor", "[\"1\"]") ==
            Of("tensor { dtype: DT_STRING tensor_shape { dim { size: 1 } } string_val: \"1\" }")
        );
    }

    DOCTEST_TEST_CASE("attr::Parser: a tensor has the dtype of the node") {
        DOCTEST_CHECK(
            Value("tensor", "1", tensorflow::DT_FLOAT) ==
            Of("tensor { dtype: DT_FLOAT float_val: 1 }")
        );
        DOCTEST_CHECK(
            Value("tensor", "1", tensorflow::DT_INT64) ==
            Of("tensor { dtype: DT_INT64 int64_val: 1 }")
        );
        DOCTEST_CHECK(
            Value("tensor", "1", tensorflow::DT_DOUBLE) ==
            Of("tensor { dtype: DT_DOUBLE double_val: 1 }")
        );
        DOCTEST_CHECK(
            Value("tensor", "255", tensorflow::DT_UINT8) ==
            Of("tensor { dtype: DT_UINT8 int_val: 255 }")
        );
        const std::string error = Value("tensor", "1.5", tensorflow::DT_INT32);
        DOCTEST_CAPTURE(error);
        DOCTEST_CHECK(error.starts_with("error: "));
        DOCTEST_CHECK(error.ends_with("; the node is of int32, --attr dtype=... changes it"));
    }

    DOCTEST_TEST_CASE("attr::Parser: an AttrValue in braces, of any type") {
        DOCTEST_CHECK(
            Value(
                "func",
                "{ func { name: \"f\" attr { key: \"T\" value { type: DT_FLOAT } } } }"
            ) == Of("func { name: \"f\" attr { key: \"T\" value { type: DT_FLOAT } } }")
        );
        DOCTEST_CHECK(Value("list(tensor)", "{ list { } }") == Of("list { }"));
        DOCTEST_CHECK(Value("int", "{ i: }").starts_with("error: not an AttrValue: "));
    }

}
