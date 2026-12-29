#include "cmd/empiric/inner/attr/parser.h"

#include <stdexcept>
#include <utility>

#include "inner/definition/text_parser.h"
#include "inner/tensor/tensor.h"
#include "tensorflow/c/c_api.h"
#include "tensorflow/c/tf_tstring.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::cmd::empiric::inner::attr {

    tensorflow::AttrValue Parser::Parse(
        const tensorflow::OpDef::AttrDef& attr,
        const std::string& text,
        const tensorflow::NodeDef& node
    ) const {
        tensorflow::AttrValue value;
        if (!text.empty() && text.front() == '{') {
            tensorflow::NodeDef wrapper;
            const std::string node_text = "attr { key: \"a\" value " + text + " }";
            try {
                wrapper = text_parser_.Node(node_text);
            } catch (const std::invalid_argument& error) {
                throw std::invalid_argument(std::string("not an AttrValue: ") + error.what());
            }

            return wrapper.attr().at("a");
        }
        const std::string& type = attr.type();
        if (type == "type") {
            value.set_type(TypeOf(text));
        } else if (type == "int") {
            value.set_i(IntOf(text));
        } else if (type == "float") {
            value.set_f(FloatOf(text));
        } else if (type == "bool") {
            value.set_b(BoolOf(text));
        } else if (type == "string") {
            value.set_s(text);
        } else if (type == "shape") {
            *value.mutable_shape() = ShapeOf(text);
        } else if (type == "func") {
            if (text.empty() || text.find_first_of(" \t[]{}\"") != std::string::npos) {
                throw std::invalid_argument(
                    "not the name of a function: '" + text + "', such as f=Double"
                );
            }
            value.mutable_func()->set_name(text);
        } else if (type == "tensor") {
            const auto dtype = node.attr().find("dtype");
            const tensorflow::DataType t = dtype != node.attr().end() ? dtype->second.type()
                                                                      : GuessedType(text);
            try {
                *value.mutable_tensor() = TensorOf(text, t);
            } catch (const std::invalid_argument& error) {
                if (dtype == node.attr().end()) {
                    throw;
                }
                throw std::invalid_argument(
                    std::string(error.what()) + "; the node is of " +
                    tensorflow::DataTypeString(t) + ", --attr dtype=... changes it"
                );
            }
        } else if (type == "list(shape)") {
            for (tensorflow::TensorShapeProto& shape : ShapesOf(text)) {
                *value.mutable_list()->add_shape() = std::move(shape);
            }
            if (!value.has_list()) {
                value.mutable_list(); // [] is an empty list, not no value
            }
        } else if (type.starts_with("list(")) {
            tensorflow::AttrValue::ListValue* list = value.mutable_list();
            const std::string element = type.substr(5, type.size() - 6);
            for (const std::string& atom : Atoms(text)) {
                if (element == "type") {
                    list->add_type(TypeOf(atom));
                } else if (element == "int") {
                    list->add_i(IntOf(atom));
                } else if (element == "float") {
                    list->add_f(FloatOf(atom));
                } else if (element == "bool") {
                    list->add_b(BoolOf(atom));
                } else if (element == "string") {
                    list->add_s(atom);
                } else if (element == "func") {
                    list->add_func()->set_name(atom);
                } else {
                    throw std::invalid_argument(
                        "a " + type + " is given in braces: '{ list { ... } }'"
                    );
                }
            }
        } else {
            throw std::invalid_argument("a " + type + " is given in braces: '{ ... }'");
        }

        return value;
    }

    tensorflow::DataType Parser::TypeOf(const std::string& text) {
        tensorflow::DataType type = tensorflow::DT_INVALID;
        if (tensorflow::DataType_Parse(text, &type) && type != tensorflow::DT_INVALID) {
            return type;
        }
        if (tensorflow::DataTypeFromString(text, &type)) {
            return type;
        }
        throw std::invalid_argument("not a type: " + text);
    }

    std::vector<std::string> Parser::Atoms(const std::string& text) {
        std::string inner = text;
        const size_t open = inner.find_first_not_of(" \t");
        if (open != std::string::npos && inner[open] == '[') {
            const size_t close = inner.find_last_not_of(" \t");
            if (inner[close] != ']') {
                throw std::invalid_argument("no ] in " + text);
            }
            inner = inner.substr(open + 1, close - open - 1);
        }
        std::vector<std::string> atoms;
        std::string atom;
        for (const char c : inner + " ") {
            if (c == ' ' || c == ',' || c == '\t') {
                if (!atom.empty()) {
                    atoms.push_back(atom);
                    atom.clear();
                }
            } else {
                atom += c;
            }
        }

        return atoms;
    }

    int64_t Parser::IntOf(const std::string& text) {
        size_t end = 0;
        int64_t value = 0;
        try {
            value = std::stoll(text, &end);
        } catch (const std::exception&) {
            end = 0;
        }
        if (end == 0 || end != text.size()) {
            throw std::invalid_argument("not an integer: " + text);
        }

        return value;
    }

    float Parser::FloatOf(const std::string& text) {
        size_t end = 0;
        float value = 0;
        try {
            value = std::stof(text, &end);
        } catch (const std::exception&) {
            end = 0;
        }
        if (end == 0 || end != text.size()) {
            throw std::invalid_argument("not a number: " + text);
        }

        return value;
    }

    bool Parser::BoolOf(const std::string& text) {
        if (text == "true" || text == "1") {
            return true;
        }
        if (text == "false" || text == "0") {
            return false;
        }
        throw std::invalid_argument("not a bool: " + text);
    }

    tensorflow::TensorShapeProto Parser::ShapeOf(const std::string& text) {
        tensorflow::TensorShapeProto shape;
        if (text == "?") {
            shape.set_unknown_rank(true);

            return shape;
        }
        for (const std::string& atom : Atoms(text)) {
            shape.add_dim()->set_size(atom == "?" ? -1 : IntOf(atom));
        }

        return shape;
    }

    std::vector<tensorflow::TensorShapeProto> Parser::ShapesOf(const std::string& text) {
        const size_t open = text.find_first_not_of(" \t");
        const size_t close = text.find_last_not_of(" \t");
        if (open == std::string::npos || text[open] != '[' || text[close] != ']') {
            throw std::invalid_argument("not shapes in brackets, such as [[] [2 3]]: " + text);
        }
        std::vector<tensorflow::TensorShapeProto> shapes;
        size_t i = open + 1;
        while (i < close) {
            const char c = text[i];
            if (c == ' ' || c == '\t' || c == ',') {
                ++i;
            } else if (c == '[') {
                const size_t end = text.find(']', i);
                if (end == std::string::npos || end >= close) { // the last ] is of the list
                    throw std::invalid_argument("no ] of a shape in " + text);
                }
                shapes.push_back(ShapeOf(text.substr(i, end - i + 1)));
                i = end + 1;
            } else if (c == '?') {
                shapes.push_back(ShapeOf("?"));
                ++i;
            } else {
                throw std::invalid_argument(
                    "not a shape in brackets nor ? at '" + text.substr(i) + "' of " + text
                );
            }
        }

        return shapes;
    }

    tensorflow::DataType Parser::GuessedType(const std::string& text) {
        if (text.find('"') != std::string::npos) {
            return tensorflow::DT_STRING;
        }
        if (text.find("true") != std::string::npos || text.find("false") != std::string::npos) {
            return tensorflow::DT_BOOL;
        }
        if (text.find_first_of(".eEn") != std::string::npos) { // n: nan, inf
            return tensorflow::DT_FLOAT;
        }

        return tensorflow::DT_INT32;
    }

    tensorflow::TensorProto Parser::TensorOf(
        const std::string& text,
        tensorflow::DataType type
    ) const {
        const ::empiric::inner::tensor::Tensor parsed = tensor_parser_.Parse(
            text,
            static_cast<TF_DataType>(type)
        );
        const TF_Tensor* t = parsed.get();
        tensorflow::TensorProto proto;
        proto.set_dtype(type);
        for (int d = 0; d < TF_NumDims(t); ++d) {
            proto.mutable_tensor_shape()->add_dim()->set_size(TF_Dim(t, d));
        }
        if (type == tensorflow::DT_STRING) {
            const auto* strings = static_cast<const TF_TString*>(TF_TensorData(t));
            for (int64_t i = 0; i < TF_TensorElementCount(t); ++i) {
                proto.add_string_val(
                    TF_TString_GetDataPointer(&strings[i]),
                    TF_TString_GetSize(&strings[i])
                );
            }

            return proto;
        }
        // The values one by one, as text, not the bytes of tensor_content.
        const void* data = TF_TensorData(t);
        const int64_t count = TF_TensorElementCount(t);
        const auto each = [&](auto* values, auto add) {
            for (int64_t i = 0; i < count; ++i) {
                add(values[i]);
            }
        };
        switch (type) {
            case tensorflow::DT_FLOAT:
                each(static_cast<const float*>(data), [&](float v) { proto.add_float_val(v); });
                break;
            case tensorflow::DT_DOUBLE:
                each(static_cast<const double*>(data), [&](double v) { proto.add_double_val(v); });
                break;
            case tensorflow::DT_INT8:
                each(static_cast<const int8_t*>(data), [&](int v) { proto.add_int_val(v); });
                break;
            case tensorflow::DT_INT16:
                each(static_cast<const int16_t*>(data), [&](int v) { proto.add_int_val(v); });
                break;
            case tensorflow::DT_INT32:
                each(static_cast<const int32_t*>(data), [&](int v) { proto.add_int_val(v); });
                break;
            case tensorflow::DT_UINT8:
                each(static_cast<const uint8_t*>(data), [&](int v) { proto.add_int_val(v); });
                break;
            case tensorflow::DT_UINT16:
                each(static_cast<const uint16_t*>(data), [&](int v) { proto.add_int_val(v); });
                break;
            case tensorflow::DT_INT64:
                each(static_cast<const int64_t*>(data), [&](int64_t v) { proto.add_int64_val(v); });
                break;
            case tensorflow::DT_UINT32:
                each(static_cast<const uint32_t*>(data), [&](uint32_t v) {
                    proto.add_uint32_val(v);
                });
                break;
            case tensorflow::DT_UINT64:
                each(static_cast<const uint64_t*>(data), [&](uint64_t v) {
                    proto.add_uint64_val(v);
                });
                break;
            case tensorflow::DT_BOOL:
                each(static_cast<const bool*>(data), [&](bool v) { proto.add_bool_val(v); });
                break;
            default:
                proto.set_tensor_content(static_cast<const char*>(data), TF_TensorByteSize(t));
        }

        return proto;
    }

}
