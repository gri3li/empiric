#include <stdexcept>
#include <string>

#include "cmd/empiric/inner/attr/converter.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/text_parser.h"
#include "tensorflow/core/framework/tensor.pb.h"
#include "unit.h"

namespace empiric::cmd::empiric::inner::attr {

    static tensorflow::TensorProto Tensor(const std::string& text) {
        return ::empiric::inner::definition::TextParser()
            .Node("attr { key: \"a\" value { tensor { " + text + " } } }")
            .attr()
            .at("a")
            .tensor();
    }

    // The tensor of `text` as `type`, or why it cannot be.
    static std::string Converted(const std::string& text, tensorflow::DataType type) {
        try {
            return ::empiric::inner::definition::TextFormatter().Message(
                Converter().Convert(Tensor(text), type)
            );
        } catch (const std::invalid_argument& error) {
            return error.what();
        }
    }

    static std::string Of(const std::string& text) {
        return ::empiric::inner::definition::TextFormatter().Message(Tensor(text));
    }

    DOCTEST_TEST_CASE("attr::Converter: the values and the shape are kept") {
        DOCTEST_CHECK(
            Converted(
                "dtype: DT_INT32 tensor_shape { dim { size: 2 } } int_val: 1 int_val: 2",
                tensorflow::DT_FLOAT
            ) == Of("dtype: DT_FLOAT tensor_shape { dim { size: 2 } } float_val: 1 float_val: 2")
        );
        // A short field repeats its last value, an empty one is zeros.
        DOCTEST_CHECK(
            Converted(
                "dtype: DT_FLOAT tensor_shape { dim { size: 2 } } float_val: 3",
                tensorflow::DT_INT64
            ) == Of("dtype: DT_INT64 tensor_shape { dim { size: 2 } } int64_val: 3 int64_val: 3")
        );
        DOCTEST_CHECK(
            Converted("dtype: DT_BOOL tensor_shape { }", tensorflow::DT_DOUBLE) ==
            Of("dtype: DT_DOUBLE tensor_shape { } double_val: 0")
        );
        DOCTEST_CHECK(
            Converted(
                "dtype: DT_INT16 tensor_shape { } tensor_content: \"\\002\\001\"",
                tensorflow::DT_INT32
            ) == Of("dtype: DT_INT32 tensor_shape { } int_val: 258")
        );
    }

    DOCTEST_TEST_CASE("attr::Converter: a value the type has not got is refused") {
        const auto refused = [](const std::string& value, tensorflow::DataType type) {
            return Converted("dtype: DT_DOUBLE tensor_shape { } double_val: " + value, type);
        };
        const std::string is_not = " of the tensor of double is not an ";
        DOCTEST_CHECK(refused("1.5", tensorflow::DT_INT32) == "the value 1.5" + is_not + "int32");
        DOCTEST_CHECK(refused("256", tensorflow::DT_UINT8) == "the value 256" + is_not + "uint8");
        DOCTEST_CHECK(refused("-1", tensorflow::DT_UINT32) == "the value -1" + is_not + "uint32");
        DOCTEST_CHECK(refused("-129", tensorflow::DT_INT8) == "the value -129" + is_not + "int8");
        DOCTEST_CHECK(refused("inf", tensorflow::DT_INT64) == "the value inf" + is_not + "int64");
        DOCTEST_CHECK(refused("nan", tensorflow::DT_INT64) == "the value nan" + is_not + "int64");
        // The last ones it has.
        DOCTEST_CHECK(
            refused("255", tensorflow::DT_UINT8) ==
            Of("dtype: DT_UINT8 tensor_shape { } int_val: 255")
        );
        DOCTEST_CHECK(
            refused("-128", tensorflow::DT_INT8) ==
            Of("dtype: DT_INT8 tensor_shape { } int_val: -128")
        );
        DOCTEST_CHECK(
            Converted(
                "dtype: DT_STRING tensor_shape { } string_val: \"1\"",
                tensorflow::DT_INT32
            ) == "cannot convert a tensor of string to int32"
        );
    }

}
