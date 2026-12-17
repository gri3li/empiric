#include "attr/attr.h"

#include <algorithm>
#include <cctype>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <memory>
#include <set>
#include <stdexcept>
#include <utility>

#include "definition/text.h"
#include "tensor/tensor.h"
#include "tensorflow/c/c_api.h"
#include "tensorflow/c/tf_tstring.h"
#include "tensorflow/core/framework/kernel_def.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"
#include "tensorflow/core/framework/tensor.pb.h"
#include "tensorflow/core/framework/types.h"
#include "tf/status.h"

namespace empiric::attr {
namespace {

// A type: float, int32, DT_FLOAT.
tensorflow::DataType TypeOf(const std::string& text) {
    tensorflow::DataType type = tensorflow::DT_INVALID;
    if (tensorflow::DataType_Parse(text, &type) && type != tensorflow::DT_INVALID) {
        return type;
    }
    if (tensorflow::DataTypeFromString(text, &type)) {
        return type;
    }
    throw std::invalid_argument("not a type: " + text);
}

// The atoms of a list: "[1 2]", "1,2", "[float, int32]", "[]".
std::vector<std::string> Atoms(const std::string& text) {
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

int64_t IntOf(const std::string& text) {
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

float FloatOf(const std::string& text) {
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

bool BoolOf(const std::string& text) {
    if (text == "true" || text == "1") {
        return true;
    }
    if (text == "false" || text == "0") {
        return false;
    }
    throw std::invalid_argument("not a bool: " + text);
}

// A shape: "[2 3]", "[? 3]" or "[-1 3]" for an unknown dimension, "?" for an
// unknown rank, "[]" for a scalar.
tensorflow::TensorShapeProto ShapeOf(const std::string& text) {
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

// The type of a tensor whose type no attribute gives, as Python guesses it:
// a quote is a string, true or false a bool, a dot or an exponent a float,
// int32 otherwise.
tensorflow::DataType GuessedType(const std::string& text) {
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

// The TensorProto of `text` in the format of src/lib/tensor/.
tensorflow::TensorProto TensorOf(const std::string& text, tensorflow::DataType type) {
    const tensor::Tensor parsed = tensor::Parse(text, static_cast<TF_DataType>(type));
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
    auto each = [&](auto* values, auto add) {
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
            each(static_cast<const uint32_t*>(data), [&](uint32_t v) { proto.add_uint32_val(v); });
            break;
        case tensorflow::DT_UINT64:
            each(static_cast<const uint64_t*>(data), [&](uint64_t v) { proto.add_uint64_val(v); });
            break;
        case tensorflow::DT_BOOL:
            each(static_cast<const bool*>(data), [&](bool v) { proto.add_bool_val(v); });
            break;
        default:
            proto.set_tensor_content(static_cast<const char*>(data), TF_TensorByteSize(t));
    }
    return proto;
}

// The value of the attribute `attr` from its text, by the type of the
// attribute in the OpDef. `node` gives the attributes set before, such as
// dtype for a tensor. A text in braces is an AttrValue in the text format, for
// what the short forms do not cover: '{ func { name: "f" } }'.
tensorflow::AttrValue AttrOf(
    const tensorflow::OpDef::AttrDef& attr,
    const std::string& text,
    const tensorflow::NodeDef& node
) {
    tensorflow::AttrValue value;
    if (!text.empty() && text.front() == '{') {
        tensorflow::NodeDef wrapper;
        const std::string node_text = "attr { key: \"a\" value " + text + " }";
        try {
            wrapper = definition::ParseNode(node_text);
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
    } else if (type == "tensor") {
        const auto dtype = node.attr().find("dtype");
        const tensorflow::DataType t =
            dtype != node.attr().end() ? dtype->second.type() : GuessedType(text);
        try {
            *value.mutable_tensor() = TensorOf(text, t);
        } catch (const std::invalid_argument& error) {
            if (dtype == node.attr().end()) {
                throw;
            }
            throw std::invalid_argument(
                std::string(error.what()) + "; the node is of " + tensorflow::DataTypeString(t) +
                ", --attr dtype=... changes it"
            );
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

const tensorflow::OpDef::AttrDef* Find(const tensorflow::OpDef& def, const std::string& name) {
    for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
        if (attr.name() == name) {
            return &attr;
        }
    }
    return nullptr;
}

// `v` as the shortest text that reads back as it: 1.5, not 1.500000.
std::string Shortest(double v) {
    char buffer[32];
    const auto [end, error] = std::to_chars(buffer, buffer + sizeof(buffer), v);
    return error == std::errc() ? std::string(buffer, end) : std::to_string(v);
}

// `text` in lower case.
std::string Lower(std::string text) {
    std::transform(text.begin(), text.end(), text.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    return text;
}

// The edit distance of `a` and `b`, of Levenshtein.
size_t Distance(const std::string& a, const std::string& b) {
    std::vector<size_t> row(b.size() + 1);
    for (size_t j = 0; j <= b.size(); ++j) {
        row[j] = j;
    }
    for (size_t i = 1; i <= a.size(); ++i) {
        size_t diagonal = row[0];
        row[0] = i;
        for (size_t j = 1; j <= b.size(); ++j) {
            const size_t above = row[j];
            row[j] =
                std::min({row[j] + 1, row[j - 1] + 1, diagonal + (a[i - 1] == b[j - 1] ? 0 : 1)});
            diagonal = above;
        }
    }
    return row[b.size()];
}

} // namespace

// The OpDef of `op`, from the registry of TensorFlow. Throws
// std::invalid_argument for an op it does not know.
tensorflow::OpDef OpDefOf(const std::string& op) {
    const std::unique_ptr<TF_Graph, decltype(&TF_DeleteGraph)> graph(TF_NewGraph(), TF_DeleteGraph);
    const std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)> buffer(
        TF_NewBuffer(),
        TF_DeleteBuffer
    );
    tf::Status status;
    TF_GraphGetOpDef(graph.get(), op.c_str(), buffer.get(), status.get());
    if (TF_GetCode(status.get()) != TF_OK) {
        const std::vector<std::string> similar = SimilarOps(op);
        std::string hint;
        for (const std::string& name : similar) {
            hint += (hint.empty() ? "" : ", ") + name;
        }
        throw std::runtime_error(
            "no op " + op + " in TensorFlow\nhint: " +
            (hint.empty() ? std::string("the names of ops are as MatMul, case counts")
                          : "did you mean " + hint + "?")
        );
    }
    tensorflow::OpDef def;
    def.ParseFromArray(buffer->data, static_cast<int>(buffer->length));
    return def;
}

tensorflow::OpList AllOps() {
    const std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)> buffer(
        TF_GetAllOpList(),
        TF_DeleteBuffer
    );
    tensorflow::OpList list;
    list.ParseFromArray(buffer->data, static_cast<int>(buffer->length));
    return list;
}

std::vector<std::string> Devices(const std::string& op) {
    tf::Status status;
    const std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)> buffer(
        TF_GetRegisteredKernelsForOp(op.c_str(), status.get()),
        TF_DeleteBuffer
    );
    status.Check("the kernels of " + op);
    tensorflow::KernelList kernels;
    kernels.ParseFromArray(buffer->data, static_cast<int>(buffer->length));
    std::set<std::string> devices;
    for (const tensorflow::KernelDef& kernel : kernels.kernel()) {
        devices.insert(kernel.device_type());
    }
    return {devices.begin(), devices.end()};
}

std::vector<std::string> SimilarOps(const std::string& op) {
    const tensorflow::OpList list = AllOps();
    const std::string wanted = Lower(op);
    // By the distance of their lower case, near enough for a typo, the
    // nearest first; or else those that have it in their name, the shortest
    // first. Internal ops, _Send and the like, are not.
    const size_t near = std::max<size_t>(1, wanted.size() / 4);
    std::vector<std::pair<size_t, std::string>> found;
    std::vector<std::pair<size_t, std::string>> containing;
    for (const tensorflow::OpDef& def : list.op()) {
        const std::string& name = def.name();
        if (name.starts_with('_')) {
            continue;
        }
        const std::string lower = Lower(name);
        const size_t distance = Distance(wanted, lower);
        if (distance <= near) {
            found.emplace_back(distance, name);
        } else if (wanted.size() >= 3 && lower.find(wanted) != std::string::npos) {
            containing.emplace_back(name.size(), name);
        }
    }
    if (found.empty()) {
        found = std::move(containing);
    }
    std::sort(found.begin(), found.end());
    std::vector<std::string> names;
    for (size_t i = 0; i < found.size() && i < 5; ++i) {
        names.push_back(found[i].second);
    }
    return names;
}

tensorflow::DataType
Set(tensorflow::NodeDef& node,
    const tensorflow::OpDef& def,
    const std::vector<std::string>& pairs) {
    tensorflow::DataType guessed = tensorflow::DT_INVALID;
    // The type a tensor had, to see whether --attr dtype changes it.
    const auto before = node.attr().find("dtype");
    const tensorflow::DataType had =
        before != node.attr().end() ? before->second.type() : tensorflow::DT_INVALID;
    // A tensor comes after the others, so that its dtype is known.
    std::vector<std::pair<const tensorflow::OpDef::AttrDef*, std::string>> tensors;
    for (const std::string& pair : pairs) {
        const size_t eq = pair.find('=');
        if (eq == std::string::npos || eq == 0) {
            throw std::invalid_argument(pair + ": not name=value");
        }
        const std::string key = pair.substr(0, eq);
        const std::string text = pair.substr(eq + 1);
        const tensorflow::OpDef::AttrDef* found = Find(def, key);
        if (!found) {
            std::string names;
            for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
                names += (names.empty() ? "" : ", ") + attr.name();
            }
            std::string message = key + ": ";
            message += def.name() + " has no attribute " + key;
            message += names.empty() ? ", it has none" : "; it has " + names;
            throw std::invalid_argument(message);
        }
        if (found->type() == "tensor") {
            tensors.emplace_back(found, text);
            continue;
        }
        try {
            (*node.mutable_attr())[key] = AttrOf(*found, text, node);
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument(key + ": " + error.what());
        }
    }
    for (const auto& [attr, text] : tensors) {
        tensorflow::AttrValue value;
        try {
            value = AttrOf(*attr, text, node);
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument(attr->name() + ": " + error.what());
        }
        const tensorflow::OpDef::AttrDef* dtype = Find(def, "dtype");
        if (value.has_tensor() && dtype && dtype->type() == "type" &&
            !node.attr().contains("dtype")) {
            (*node.mutable_attr())["dtype"].set_type(value.tensor().dtype());
            guessed = value.tensor().dtype();
        }
        (*node.mutable_attr())[attr->name()] = value;
    }
    // A new dtype without a new value: the value of the node becomes of it,
    // or the node would say one type and hold another.
    const auto now = node.attr().find("dtype");
    if (now == node.attr().end() || now->second.value_case() != tensorflow::AttrValue::kType ||
        now->second.type() == had) {
        return guessed;
    }
    for (auto& [name, value] : *node.mutable_attr()) {
        const bool given = std::any_of(tensors.begin(), tensors.end(), [&](const auto& tensor) {
            return tensor.first->name() == name;
        });
        if (value.has_tensor() && !given && value.tensor().dtype() != now->second.type()) {
            try {
                *value.mutable_tensor() = Convert(value.tensor(), now->second.type());
            } catch (const std::invalid_argument& error) {
                throw std::invalid_argument("dtype: " + std::string(error.what()));
            }
        }
    }
    return guessed;
}

tensorflow::TensorProto Convert(const tensorflow::TensorProto& tensor, tensorflow::DataType type) {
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
        if (integer && v != std::trunc(v)) {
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

std::vector<std::string> Inferred(const tensorflow::OpDef& def) {
    std::vector<std::string> names;
    for (const tensorflow::OpDef::ArgDef& arg : def.input_arg()) {
        for (const std::string& name : {arg.type_attr(), arg.number_attr(), arg.type_list_attr()}) {
            if (!name.empty()) {
                names.push_back(name);
            }
        }
    }
    return names;
}

} // namespace empiric::attr
