#include "cmd/empiric/inner/attr/converter.h"

#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <limits>
#include <stdexcept>
#include <vector>

#include "tensorflow/core/framework/types.h"

namespace empiric::cmd::empiric::inner::attr {

    tensorflow::TensorProto Converter::Convert(
        const tensorflow::TensorProto& tensor,
        tensorflow::DataType type
    ) const {
        using tensorflow::DataType;
        const std::string from = tensorflow::DataTypeString(tensor.dtype());
        const std::string to = tensorflow::DataTypeString(type);
        std::string cannot = "cannot convert a tensor of ";
        cannot += from;
        cannot += " to ";
        cannot += to;
        int64_t count = 1;
        for (const tensorflow::TensorShapeProto::Dim& dim : tensor.tensor_shape().dim()) {
            count *= dim.size();
        }
        // The values as doubles, from the field of the type or the bytes of
        // tensor_content. A field shorter than the tensor repeats its last value,
        // as TensorFlow reads it; an empty one is zeros.
        std::vector<double> values;
        const auto take = [&](const auto& field) {
            for (const auto v : field) {
                values.push_back(static_cast<double>(v));
            }
        };
        const auto bytes = [&]<typename T>(T) {
            const std::string& content = tensor.tensor_content();
            for (size_t at = 0; at + sizeof(T) <= content.size(); at += sizeof(T)) {
                T v;
                std::memcpy(&v, content.data() + at, sizeof(T));
                values.push_back(static_cast<double>(v));
            }
        };
        const bool content = !tensor.tensor_content().empty();
        switch (tensor.dtype()) {
            case tensorflow::DT_FLOAT:
                content ? bytes(float{}) : take(tensor.float_val());
                break;
            case tensorflow::DT_DOUBLE:
                content ? bytes(double{}) : take(tensor.double_val());
                break;
            case tensorflow::DT_INT8:
                content ? bytes(int8_t{}) : take(tensor.int_val());
                break;
            case tensorflow::DT_INT16:
                content ? bytes(int16_t{}) : take(tensor.int_val());
                break;
            case tensorflow::DT_INT32:
                content ? bytes(int32_t{}) : take(tensor.int_val());
                break;
            case tensorflow::DT_UINT8:
                content ? bytes(uint8_t{}) : take(tensor.int_val());
                break;
            case tensorflow::DT_UINT16:
                content ? bytes(uint16_t{}) : take(tensor.int_val());
                break;
            case tensorflow::DT_INT64:
                content ? bytes(int64_t{}) : take(tensor.int64_val());
                break;
            case tensorflow::DT_UINT32:
                content ? bytes(uint32_t{}) : take(tensor.uint32_val());
                break;
            case tensorflow::DT_UINT64:
                content ? bytes(uint64_t{}) : take(tensor.uint64_val());
                break;
            case tensorflow::DT_BOOL:
                content ? bytes(bool{}) : take(tensor.bool_val());
                break;
            default:
                throw std::invalid_argument(cannot);
        }
        while (static_cast<int64_t>(values.size()) < count) {
            values.push_back(values.empty() ? 0.0 : values.back());
        }
        tensorflow::TensorProto out;
        out.set_dtype(type);
        *out.mutable_tensor_shape() = tensor.tensor_shape();
        const bool integer = type != tensorflow::DT_FLOAT && type != tensorflow::DT_DOUBLE &&
            type != tensorflow::DT_BOOL;
        for (int64_t i = 0; i < count; ++i) {
            const double v = values[static_cast<size_t>(i)];
            if (integer && !Fits(v, type)) {
                std::string message = "the value " + Shortest(v);
                message += " of the tensor of " + from;
                message += " is not an " + to;
                throw std::invalid_argument(message);
            }
            switch (type) {
                case tensorflow::DT_FLOAT:
                    out.add_float_val(static_cast<float>(v));
                    break;
                case tensorflow::DT_DOUBLE:
                    out.add_double_val(v);
                    break;
                case tensorflow::DT_INT8:
                case tensorflow::DT_INT16:
                case tensorflow::DT_INT32:
                case tensorflow::DT_UINT8:
                case tensorflow::DT_UINT16:
                    out.add_int_val(static_cast<int>(v));
                    break;
                case tensorflow::DT_INT64:
                    out.add_int64_val(static_cast<int64_t>(v));
                    break;
                case tensorflow::DT_UINT32:
                    out.add_uint32_val(static_cast<uint32_t>(v));
                    break;
                case tensorflow::DT_UINT64:
                    out.add_uint64_val(static_cast<uint64_t>(v));
                    break;
                case tensorflow::DT_BOOL:
                    out.add_bool_val(v != 0);
                    break;
                default:
                    throw std::invalid_argument(cannot);
            }
        }

        return out;
    }

    bool Converter::Fits(double v, tensorflow::DataType type) {
        const auto in = [v]<typename T>(T) {
            return v == std::trunc(v) &&
                v >= static_cast<double>(std::numeric_limits<T>::lowest()) &&
                v < std::ldexp(1.0, std::numeric_limits<T>::digits); // the greatest and 1
        };
        switch (type) {
            case tensorflow::DT_INT8:
                return in(int8_t{});
            case tensorflow::DT_INT16:
                return in(int16_t{});
            case tensorflow::DT_INT32:
                return in(int32_t{});
            case tensorflow::DT_INT64:
                return in(int64_t{});
            case tensorflow::DT_UINT8:
                return in(uint8_t{});
            case tensorflow::DT_UINT16:
                return in(uint16_t{});
            case tensorflow::DT_UINT32:
                return in(uint32_t{});
            case tensorflow::DT_UINT64:
                return in(uint64_t{});
            default:
                return true; // not a number: refused by its type
        }
    }

    std::string Converter::Shortest(double v) {
        char buffer[32];
        const auto [end, error] = std::to_chars(buffer, buffer + sizeof(buffer), v);

        return error == std::errc() ? std::string(buffer, end) : std::to_string(v);
    }

}
