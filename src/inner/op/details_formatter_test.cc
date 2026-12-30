#include <stdexcept>
#include <string>

#include "inner/definition/text_formatter.h"
#include "inner/op/attr_formatter.h"
#include "inner/op/details_formatter.h"
#include "inner/op/example_builder.h"
#include "inner/op/registry.h"
#include "inner/op/signature_formatter.h"
#include "inner/text/colorizer.h"
#include "unit.h"

namespace empiric::inner::op {

    static std::string Details(const std::string& op, bool colors = false) {
        const definition::TextFormatter texts;
        const Registry registry;
        const text::Colorizer colorizer(colors);
        const SignatureFormatter signatures(colorizer);
        const AttrFormatter attrs(texts);
        const ExampleBuilder examples;

        return DetailsFormatter(registry, signatures, colorizer, attrs, examples)
            .Format(registry.Get(op));
    }

    static bool Contains(const std::string& text, const std::string& part) {
        return text.find(part) != std::string::npos;
    }

    DOCTEST_TEST_CASE("DetailsFormatter: the signature, the kernels, the attributes, an example") {
        // TensorFlow for x86_64 has kernels for GPU too, that for ARM has not.
        std::string mul = Details("MatMul");
        const std::string gpu = "\nkernels CPU, GPU\n";
        if (const size_t at = mul.find(gpu); at != std::string::npos) {
            mul.replace(at, gpu.size(), "\nkernels CPU\n");
        }
        DOCTEST_CHECK(mul == R"(MatMul(a: T, b: T) -> product: T

kernels CPU

attrs
  transpose_a bool = false
  transpose_b bool = false
  T           type, one of bfloat16 half float double int32 int64 uint8 uint16 uint32 uint64 complex64 complex128
  grad_a      bool = false
  grad_b      bool = false

example
  empiric node mk nodes/matmul.pbtxt MatMul --input a --input b
)");
        const std::string add = Details("AddN");
        DOCTEST_CHECK(add.starts_with("AddN(inputs: N * T) -> sum: T\n"));
        DOCTEST_CHECK(Contains(add, "\n  N int, >= 1\n"));
        DOCTEST_CHECK(
            Contains(add, "\n  empiric node mk nodes/addn.pbtxt AddN --input inputs --input ...\n")
        );
        DOCTEST_CHECK(Contains(
            Details("Conv2D"),
            "\n  data_format       string, one of \"NHWC\" \"NCHW\" = \"NHWC\"\n"
        ));
        DOCTEST_CHECK(Contains(Details("NoOp"), "\nattrs\n-\n"));
        DOCTEST_CHECK(
            Contains(Details("PyFunc"), "\nkernels none: a server of empiricd does not run it\n")
        );
    }

    DOCTEST_TEST_CASE("DetailsFormatter: the colors, and the text is the same without them") {
        const auto p = [](const std::string& code, const std::string& text) {
            std::string painted = "\033[";
            return painted.append(code).append("m").append(text).append("\033[0m");
        };
        std::string out = Details("DecodeCSV", true);
        DOCTEST_CHECK(out.starts_with(
            p("1", "DecodeCSV") + p("2", "(") + "records: " + p("94", "string") + p("2", ",") +
            " record_defaults: " + p("94", "OUT_TYPE") + p("2", ")") + " " + p("2", "->") +
            " output: " + p("94", "OUT_TYPE") + "\n"
        ));
        DOCTEST_CHECK(Contains(out, "\nkernels " + p("94", "CPU") + "\n"));
        DOCTEST_CHECK(Contains(out, "\nattrs\n"));
        DOCTEST_CHECK(Contains(
            Details("PyFunc", true),
            "\nkernels " + p("1;31", "none: a server of empiricd does not run it") + "\n"
        ));
        for (size_t at = out.find('\033'); at != std::string::npos; at = out.find('\033')) {
            out.erase(at, out.find('m', at) - at + 1);
        }
        DOCTEST_CHECK(out == Details("DecodeCSV"));
    }

    DOCTEST_TEST_CASE("op::Registry: an op that is not there has those near it") {
        const auto error = [](const std::string& op) -> std::string {
            try {
                Registry().Get(op);
            } catch (const std::runtime_error& failure) {
                return failure.what();
            }

            return "no error";
        };
        DOCTEST_CHECK(error("matmul") == "no op matmul in TensorFlow\nhint: did you mean MatMul?");
        DOCTEST_CHECK(
            error("Qwertyuiop") ==
            "no op Qwertyuiop in TensorFlow\nhint: the names of ops are as MatMul, case counts"
        );
    }

}
