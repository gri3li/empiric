#include "inner/tensor/parser.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <stdexcept>
#include <utility>

#include "tensorflow/c/tf_tstring.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::inner::tensor {

    class Parser::Cursor {
      public:
        explicit Cursor(const std::string& text)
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

    Tensor Parser::Parse(const std::string& text, TF_DataType type) const {
        std::vector<int64_t> dims;
        std::vector<std::string> atoms;
        const size_t first = text.find_first_not_of(" \t\n");
        const bool plain_string = type == TF_STRING && first != std::string::npos &&
            text[first] != '[' && text[first] != '"';
        if (plain_string) {
            atoms.push_back(text);
        } else {
            Shape(Cursor(text).Whole(), 0, dims, atoms);
        }
        if (!dims.empty() && atoms.empty() && dims.back() != 0) {
            throw std::invalid_argument("the lists are not of one shape");
        }

        const size_t size = type == TF_STRING ? sizeof(TF_TString) : TF_DataTypeSize(type);
        if (size == 0) {
            const auto name = static_cast<tensorflow::DataType>(type);
            throw std::invalid_argument(
                "cannot read a tensor of " + tensorflow::DataTypeString(name)
            );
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

    void Parser::Shape(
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
    void Parser::FillNumbers(TF_Tensor* tensor, const std::vector<std::string>& atoms) {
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

}
