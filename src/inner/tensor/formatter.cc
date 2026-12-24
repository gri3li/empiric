#include "inner/tensor/formatter.h"

#include <charconv>
#include <cstdio>
#include <utility>

#include "inner/tf/status.h"
#include "tensorflow/c/tf_tstring.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::inner::tensor {

    std::string Formatter::Format(const TF_Tensor* tensor) const {
        const Element element = ElementOf(tensor);
        const std::vector<int64_t> dims = Dims(tensor);
        std::string text;
        if (dims.empty()) {
            text = element(0);
        } else {
            Append(text, element, dims, 0, 0, false);
        }

        return text + "\n";
    }

    std::vector<std::string> Formatter::Rows(const TF_Tensor* tensor) const {
        const Element element = ElementOf(tensor);
        const std::vector<int64_t> dims = Dims(tensor);
        if (dims.empty()) {
            return {element(0)};
        }
        const std::vector<int64_t> row(dims.begin() + 1, dims.end());
        int64_t step = 1;
        for (const int64_t dim : row) {
            step *= dim;
        }
        std::vector<std::string> rows;
        for (int64_t i = 0; i < dims[0]; ++i) {
            std::string text;
            if (row.empty()) {
                text = element(i);
            } else {
                Append(text, element, row, 0, i * step, true);
            }
            rows.push_back(std::move(text));
        }

        return rows;
    }

    template <typename T>
    Formatter::Element Formatter::Numbers(const TF_Tensor* tensor) {
        const T* data = static_cast<const T*>(TF_TensorData(tensor));

        return [data](int64_t i) {
            char buffer[64];
            const auto [end, error] = std::to_chars(buffer, buffer + sizeof(buffer), data[i]);

            return std::string(buffer, error == std::errc() ? end : buffer);
        };
    }

    std::string Formatter::Quoted(const char* data, size_t size) {
        std::string text = "\"";
        for (size_t k = 0; k < size; ++k) {
            const auto c = static_cast<unsigned char>(data[k]);
            if (c == '"' || c == '\\') {
                text += '\\';
                text += static_cast<char>(c);
            } else if (c == '\n') {
                text += "\\n";
            } else if (c == '\t') {
                text += "\\t";
            } else if (c < 0x20 || c >= 0x7f) {
                char escape[8];
                std::snprintf(escape, sizeof(escape), "\\x%02x", c);
                text += escape;
            } else {
                text += static_cast<char>(c);
            }
        }

        return text + "\"";
    }

    Formatter::Element Formatter::ElementOf(const TF_Tensor* tensor) {
        switch (TF_TensorType(tensor)) {
            case TF_FLOAT:
                return Numbers<float>(tensor);
            case TF_DOUBLE:
                return Numbers<double>(tensor);
            case TF_INT8:
                return Numbers<int8_t>(tensor);
            case TF_INT16:
                return Numbers<int16_t>(tensor);
            case TF_INT32:
                return Numbers<int32_t>(tensor);
            case TF_INT64:
                return Numbers<int64_t>(tensor);
            case TF_UINT8:
                return Numbers<uint8_t>(tensor);
            case TF_UINT16:
                return Numbers<uint16_t>(tensor);
            case TF_UINT32:
                return Numbers<uint32_t>(tensor);
            case TF_UINT64:
                return Numbers<uint64_t>(tensor);
            case TF_BOOL: {
                const bool* data = static_cast<const bool*>(TF_TensorData(tensor));

                return [data](int64_t i) {
                    return std::string(data[i] ? "true" : "false");
                };
            }
            case TF_STRING: {
                const auto* data = static_cast<const TF_TString*>(TF_TensorData(tensor));

                return [data](int64_t i) {
                    return Quoted(TF_StringGetDataPointer(&data[i]), TF_StringGetSize(&data[i]));
                };
            }
            default:
                break;
        }
        const auto type = static_cast<tensorflow::DataType>(TF_TensorType(tensor));
        throw tf::Error("cannot show a tensor of " + tensorflow::DataTypeString(type));
    }

    void Formatter::Append(
        std::string& text,
        const Element& element,
        const std::vector<int64_t>& dims,
        size_t d,
        int64_t first,
        bool one_line
    ) {
        int64_t step = 1;
        for (size_t k = d + 1; k < dims.size(); ++k) {
            step *= dims[k];
        }
        text += '[';
        for (int64_t i = 0; i < dims[d]; ++i) {
            if (i > 0) {
                text += d + 1 == dims.size() || one_line ? " " : "\n" + std::string(d + 1, ' ');
            }
            if (d + 1 == dims.size()) {
                text += element(first + i);
            } else {
                Append(text, element, dims, d + 1, first + i * step, one_line);
            }
        }
        text += ']';
    }

    std::vector<int64_t> Formatter::Dims(const TF_Tensor* tensor) {
        std::vector<int64_t> dims(static_cast<size_t>(TF_NumDims(tensor)));
        for (size_t d = 0; d < dims.size(); ++d) {
            dims[d] = TF_Dim(tensor, static_cast<int>(d));
        }

        return dims;
    }

}
