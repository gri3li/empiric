#include "inner/probe/converter.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <stdexcept>

#include "inner/probe/mode.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::inner::probe {

    std::vector<Field> Converter::Convert(int mode, const TF_Tensor* sum) const {
        const auto size = static_cast<int>(TF_TensorElementCount(sum));
        const auto* v = static_cast<const double*>(TF_TensorData(sum));
        const auto need = [size](int count) {
            if (size != count) {
                throw std::invalid_argument(
                    "a sum of " + std::to_string(size) + " values, not " + std::to_string(count)
                );
            }
        };
        if (TF_TensorType(sum) != TF_DOUBLE) {
            throw std::invalid_argument("a sum not of doubles");
        }
        switch (mode) {
            case Mode::kCurtHealth:
                need(2);

                return {{"inf or nan", v[1] != 0 ? "yes" : "no"}};
            case Mode::kConciseHealth:
                need(5);

                return {
                    {"size", Number(v[1])},
                    {"-inf", Number(v[2])},
                    {"+inf", Number(v[3])},
                    {"nan", Number(v[4])}
                };
            case Mode::kFullHealth:
                need(11);

                return {
                    {"type", TypeName(v[2])},
                    {"rank", Number(v[3])},
                    {"size", Number(v[4])},
                    {"-inf", Number(v[5])},
                    {"+inf", Number(v[6])},
                    {"nan", Number(v[7])},
                    {"negative", Number(v[8])},
                    {"zero", Number(v[9])},
                    {"positive", Number(v[10])}
                };
            case Mode::kShape:
                need(kShapeSize);

                return {{"type", TypeName(v[1])}, {"shape", ShapeText(v)}, {"size", Number(v[3])}};
            case Mode::kNumericsValue: {
                need(kShapeSize + 5);
                const double* stats = v + kShapeSize;
                // No value but NaN: no least, greatest nor mean.
                const bool none = v[3] - stats[3] <= 0;
                const auto value = [none](double x) {
                    return none ? std::string("-") : Number(x);
                };

                return {
                    {"type", TypeName(v[1])},
                    {"shape", ShapeText(v)},
                    {"size", Number(v[3])},
                    {"min", value(stats[0])},
                    {"max", value(stats[1])},
                    {"mean", value(stats[2])},
                    {"nan", Number(stats[3])},
                    {"inf", Number(stats[4])}
                };
            }
            default:
                throw std::invalid_argument("no sum to decode of the mode " + std::to_string(mode));
        }
    }

    std::string Converter::Number(double value) {
        if (std::isnan(value)) {
            return "nan";
        }
        if (std::isinf(value)) {
            return value > 0 ? "inf" : "-inf";
        }
        char text[64];
        const std::to_chars_result result = std::to_chars(text, text + sizeof(text), value);

        return std::string(text, result.ptr);
    }

    std::string Converter::TypeName(double value) {
        return tensorflow::DataTypeString(
            static_cast<tensorflow::DataType>(static_cast<int>(value))
        );
    }

    std::string Converter::ShapeText(const double* sum) {
        const int rank = static_cast<int>(sum[2]);
        std::string text = "[";
        if (rank > 6) {
            text += "…";
        }
        const int shown = std::min(rank, 6);
        for (int d = 0; d < shown; ++d) {
            text += text.size() > 1 ? " " : "";
            text += Number(sum[4 + d]);
        }

        return text + "]";
    }

}
