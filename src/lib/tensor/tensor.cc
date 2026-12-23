#include "tensor/tensor.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cstdint>
#include <cstdio>
#include <functional>
#include <stdexcept>
#include <utility>
#include <vector>

#include "inner/tf/status.h"
#include "tensorflow/c/tf_tstring.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::tensor {
namespace {

// The text of the element i of a tensor.
using Element = std::function<std::string(int64_t)>;

template <typename T>
Element Numbers(const TF_Tensor* tensor) {
    const T* data = static_cast<const T*>(TF_TensorData(tensor));
    return [data](int64_t i) {
        char buffer[64];
        const auto [end, error] = std::to_chars(buffer, buffer + sizeof(buffer), data[i]);
        return std::string(buffer, error == std::errc() ? end : buffer);
    };
}

// A string in double quotes: a quote, a backslash and a byte that is not
// printable are escaped, as in C.
std::string Quoted(const char* data, size_t size) {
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

Element ElementOf(const TF_Tensor* tensor) {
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
    throw inner::tf::Error("cannot show a tensor of " + tensorflow::DataTypeString(type));
}

// Appends the elements from `first` of the dimension `d` and those under it,
// as nested brackets. A line of a matrix starts under the one above it, unless
// `one_line`.
void Append(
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

std::vector<int64_t> Dims(const TF_Tensor* tensor) {
    std::vector<int64_t> dims(static_cast<size_t>(TF_NumDims(tensor)));
    for (size_t d = 0; d < dims.size(); ++d) {
        dims[d] = TF_Dim(tensor, static_cast<int>(d));
    }
    return dims;
}

} // namespace

std::string Text(const TF_Tensor* tensor) {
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

std::vector<std::string> Rows(const TF_Tensor* tensor) {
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

} // namespace empiric::tensor

namespace empiric::tensor {
namespace {

// A text parsed: an element, or a list of them in brackets.
struct Item {
    bool list = false;
    std::string atom; // an element, unquoted
    std::vector<Item> items; // of a list
};

class Parser {
public:
    explicit Parser(const std::string& text)
        : text_(text) {}

    // The whole text: a value, or a vector of values with commas and no
    // brackets.
    Item Whole() {
        Item first = Value();
        SkipSpace();
        if (pos_ == text_.size()) {
            return first;
        }
        if (text_[pos_] != ',' || first.list) {
            Fail("an unexpected " + std::string(1, text_[pos_]));
        }
        Item vector{.list = true, .atom = {}, .items = {std::move(first)}};
        while (pos_ < text_.size() && text_[pos_] == ',') {
            ++pos_;
            vector.items.push_back(Value());
            SkipSpace();
        }
        if (pos_ != text_.size()) {
            Fail("an unexpected " + std::string(1, text_[pos_]));
        }
        return vector;
    }

private:
    void SkipSpace() {
        while (pos_ < text_.size() && std::isspace(static_cast<unsigned char>(text_[pos_]))) {
            ++pos_;
        }
    }

    [[noreturn]] void Fail(const std::string& why) const {
        throw std::invalid_argument(why + " at " + std::to_string(pos_ + 1) + " in " + text_);
    }

    Item Value() {
        SkipSpace();
        if (pos_ == text_.size()) {
            Fail("no value");
        }
        if (text_[pos_] == '[') {
            ++pos_;
            Item list{.list = true, .atom = {}, .items = {}};
            for (;;) {
                SkipSpace();
                while (pos_ < text_.size() && text_[pos_] == ',') {
                    ++pos_;
                    SkipSpace();
                }
                if (pos_ == text_.size()) {
                    Fail("no ]");
                }
                if (text_[pos_] == ']') {
                    ++pos_;
                    return list;
                }
                list.items.push_back(Value());
            }
        }
        if (text_[pos_] == '"') {
            return {.list = false, .atom = Quoted(), .items = {}};
        }
        const size_t begin = pos_;
        while (pos_ < text_.size() && text_[pos_] != ',' && text_[pos_] != '[' &&
               text_[pos_] != ']' && !std::isspace(static_cast<unsigned char>(text_[pos_]))) {
            ++pos_;
        }
        return {.list = false, .atom = text_.substr(begin, pos_ - begin), .items = {}};
    }

    // A string in double quotes, with the escapes of Text().
    std::string Quoted() {
        ++pos_;
        std::string atom;
        while (pos_ < text_.size() && text_[pos_] != '"') {
            char c = text_[pos_++];
            if (c == '\\') {
                if (pos_ == text_.size()) {
                    break;
                }
                c = text_[pos_++];
                if (c == 'n') {
                    c = '\n';
                } else if (c == 't') {
                    c = '\t';
                } else if (c == 'x' && pos_ + 2 <= text_.size()) {
                    c = static_cast<char>(std::stoi(text_.substr(pos_, 2), nullptr, 16));
                    pos_ += 2;
                }
            }
            atom += c;
        }
        if (pos_ == text_.size()) {
            Fail("no closing \"");
        }
        ++pos_;
        return atom;
    }

    const std::string& text_;
    size_t pos_ = 0;
};

// The dimensions of `item`, checked to be the same in every list of a level;
// its elements in order go to `atoms`.
void Shape(
    const Item& item,
    size_t d,
    std::vector<int64_t>& dims,
    std::vector<std::string>& atoms
) {
    if (!item.list) {
        if (d != dims.size()) {
            throw std::invalid_argument("the lists are not of one shape");
        }
        atoms.push_back(item.atom);
        return;
    }
    if (d == dims.size()) {
        if (!atoms.empty()) {
            throw std::invalid_argument("the lists are not of one shape");
        }
        dims.push_back(static_cast<int64_t>(item.items.size()));
    } else if (dims[d] != static_cast<int64_t>(item.items.size())) {
        throw std::invalid_argument("the lists are not of one shape");
    }
    for (const Item& sub : item.items) {
        Shape(sub, d + 1, dims, atoms);
    }
}

template <typename T>
void FillNumbers(TF_Tensor* tensor, const std::vector<std::string>& atoms) {
    T* data = static_cast<T*>(TF_TensorData(tensor));
    for (size_t i = 0; i < atoms.size(); ++i) {
        const std::string& atom = atoms[i];
        const char* end = atom.data() + atom.size();
        const auto [rest, error] = std::from_chars(atom.data(), end, data[i]);
        if (error != std::errc() || rest != end) {
            throw std::invalid_argument("not a number of its type: " + atom);
        }
    }
}

} // namespace

Tensor Parse(const std::string& text, TF_DataType type) {
    std::vector<int64_t> dims;
    std::vector<std::string> atoms;
    const size_t first = text.find_first_not_of(" \t\n");
    const bool plain_string =
        type == TF_STRING && first != std::string::npos && text[first] != '[' && text[first] != '"';
    if (plain_string) {
        atoms.push_back(text);
    } else {
        Shape(Parser(text).Whole(), 0, dims, atoms);
    }
    if (!dims.empty() && atoms.empty() && dims.back() != 0) {
        throw std::invalid_argument("the lists are not of one shape");
    }

    const size_t size = type == TF_STRING ? sizeof(TF_TString) : TF_DataTypeSize(type);
    if (size == 0) {
        const auto name = static_cast<tensorflow::DataType>(type);
        throw std::invalid_argument("cannot read a tensor of " + tensorflow::DataTypeString(name));
    }
    Tensor tensor(
        TF_AllocateTensor(
            type,
            dims.data(),
            static_cast<int>(dims.size()),
            std::max<size_t>(atoms.size(), 1) * size
        ),
        TF_DeleteTensor
    );
    switch (type) {
        case TF_FLOAT:
            FillNumbers<float>(tensor.get(), atoms);
            break;
        case TF_DOUBLE:
            FillNumbers<double>(tensor.get(), atoms);
            break;
        case TF_INT8:
            FillNumbers<int8_t>(tensor.get(), atoms);
            break;
        case TF_INT16:
            FillNumbers<int16_t>(tensor.get(), atoms);
            break;
        case TF_INT32:
            FillNumbers<int32_t>(tensor.get(), atoms);
            break;
        case TF_INT64:
            FillNumbers<int64_t>(tensor.get(), atoms);
            break;
        case TF_UINT8:
            FillNumbers<uint8_t>(tensor.get(), atoms);
            break;
        case TF_UINT16:
            FillNumbers<uint16_t>(tensor.get(), atoms);
            break;
        case TF_UINT32:
            FillNumbers<uint32_t>(tensor.get(), atoms);
            break;
        case TF_UINT64:
            FillNumbers<uint64_t>(tensor.get(), atoms);
            break;
        case TF_BOOL: {
            bool* data = static_cast<bool*>(TF_TensorData(tensor.get()));
            for (size_t i = 0; i < atoms.size(); ++i) {
                if (atoms[i] == "true" || atoms[i] == "1") {
                    data[i] = true;
                } else if (atoms[i] == "false" || atoms[i] == "0") {
                    data[i] = false;
                } else {
                    throw std::invalid_argument("not a bool: " + atoms[i]);
                }
            }
            break;
        }
        case TF_STRING: {
            auto* data = static_cast<TF_TString*>(TF_TensorData(tensor.get()));
            for (size_t i = 0; i < atoms.size(); ++i) {
                TF_StringInit(&data[i]);
                TF_StringCopy(&data[i], atoms[i].data(), atoms[i].size());
            }
            break;
        }
        default: {
            const auto name = static_cast<tensorflow::DataType>(type);
            throw std::invalid_argument(
                "cannot read a tensor of " + tensorflow::DataTypeString(name)
            );
        }
    }
    return tensor;
}

} // namespace empiric::tensor
