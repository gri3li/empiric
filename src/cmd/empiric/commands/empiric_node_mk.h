// empiric node mk <node> <op> [-i input]... [--attr name=value]...
// [--device device] [--dry-run]: makes a node file of a mount without writing
// its text by hand. It builds the NodeDef, checks it as empiricd does, against
// one version of graph.pbtxt, and prints why it is refused, before it writes
// anything. Then it writes the file, as cp would; --dry-run prints the text
// instead.

#pragma once

#include <CLI/CLI.hpp>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <fcntl.h>
#include <filesystem>
#include <memory>
#include <stdexcept>
#include <string>
#include <unistd.h>
#include <vector>

#include "client/client.h"
#include "definition/check.h"
#include "definition/edit.h"
#include "definition/text.h"
#include "layout/layout.h"
#include "tensor/tensor.h"
#include "tensorflow/c/c_api.h"
#include "tensorflow/c/tf_tstring.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"
#include "tensorflow/core/framework/tensor.pb.h"
#include "tensorflow/core/framework/types.h"
#include "tf/status.h"

namespace empiric {

// What only empiric node mk uses.
namespace mk {

// The OpDef of `op`, from the registry of TensorFlow. Throws
// std::invalid_argument for an op it does not know.
inline tensorflow::OpDef OpDefOf(const std::string& op) {
    const std::unique_ptr<TF_Graph, decltype(&TF_DeleteGraph)> graph(TF_NewGraph(), TF_DeleteGraph);
    const std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)> buffer(
        TF_NewBuffer(),
        TF_DeleteBuffer
    );
    tf::Status status;
    TF_GraphGetOpDef(graph.get(), op.c_str(), buffer.get(), status.get());
    if (TF_GetCode(status.get()) != TF_OK) {
        throw std::invalid_argument("no op " + op + ": " + TF_Message(status.get()));
    }
    tensorflow::OpDef def;
    def.ParseFromArray(buffer->data, static_cast<int>(buffer->length));
    return def;
}

// A type: float, int32, DT_FLOAT.
inline tensorflow::DataType TypeOf(const std::string& text) {
    tensorflow::DataType type;
    if (tensorflow::DataType_Parse(text, &type) && type != tensorflow::DT_INVALID) {
        return type;
    }
    if (tensorflow::DataTypeFromString(text, &type)) {
        return type;
    }
    throw std::invalid_argument("not a type: " + text);
}

// The atoms of a list: "[1 2]", "1,2", "[float, int32]", "[]".
inline std::vector<std::string> Atoms(const std::string& text) {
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

inline int64_t IntOf(const std::string& text) {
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

inline float FloatOf(const std::string& text) {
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

inline bool BoolOf(const std::string& text) {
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
inline tensorflow::TensorShapeProto ShapeOf(const std::string& text) {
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
inline tensorflow::DataType GuessedType(const std::string& text) {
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
inline tensorflow::TensorProto TensorOf(const std::string& text, tensorflow::DataType type) {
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
inline tensorflow::AttrValue AttrOf(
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
        *value.mutable_tensor() = TensorOf(text, t);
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

// The NodeDef of the command line. A tensor attribute comes after the others,
// so that its dtype is known; a dtype that no --attr gives is the one of the
// tensor, as in Python.
inline tensorflow::NodeDef Build(
    const std::string& name,
    const std::string& op,
    const std::vector<std::string>& inputs,
    const std::vector<std::string>& attrs,
    const std::string& device
) {
    const tensorflow::OpDef def = OpDefOf(op);
    tensorflow::NodeDef node;
    node.set_name(name);
    node.set_op(op);
    for (const std::string& input : inputs) {
        node.add_input(input);
    }
    node.set_device(device);
    std::vector<std::pair<const tensorflow::OpDef::AttrDef*, std::string>> tensors;
    for (const std::string& pair : attrs) {
        const size_t eq = pair.find('=');
        if (eq == std::string::npos || eq == 0) {
            throw std::invalid_argument("--attr " + pair + ": not name=value");
        }
        const std::string key = pair.substr(0, eq);
        const std::string text = pair.substr(eq + 1);
        const tensorflow::OpDef::AttrDef* found = nullptr;
        for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
            if (attr.name() == key) {
                found = &attr;
            }
        }
        if (!found) {
            std::string names;
            for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
                names += (names.empty() ? "" : ", ") + attr.name();
            }
            throw std::invalid_argument(
                "--attr " + key + ": " + op + " has no attribute " + key +
                (names.empty() ? ", it has none" : "; it has " + names)
            );
        }
        if (found->type() == "tensor") {
            tensors.emplace_back(found, text);
            continue;
        }
        try {
            (*node.mutable_attr())[key] = AttrOf(*found, text, node);
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument("--attr " + key + ": " + error.what());
        }
    }
    for (const auto& [attr, text] : tensors) {
        tensorflow::AttrValue value;
        try {
            value = AttrOf(*attr, text, node);
        } catch (const std::invalid_argument& error) {
            throw std::invalid_argument("--attr " + attr->name() + ": " + error.what());
        }
        if (value.has_tensor() && !node.attr().contains("dtype")) {
            for (const tensorflow::OpDef::AttrDef& a : def.attr()) {
                if (a.name() == "dtype" && a.type() == "type") {
                    (*node.mutable_attr())["dtype"].set_type(value.tensor().dtype());
                }
            }
        }
        (*node.mutable_attr())[attr->name()] = value;
    }
    return node;
}

// Checks `node` as empiricd checks a new node: the structure of the graph,
// then TensorFlow. Returns the node as TensorFlow completes it, with its
// default attributes. Throws std::runtime_error with the reason.
inline tensorflow::NodeDef
Check(const tensorflow::GraphDef& graph, const tensorflow::NodeDef& node) {
    tensorflow::GraphDef def = graph;
    try {
        definition::Put(def, node);
    } catch (const definition::EditError& error) {
        throw std::runtime_error(error.what());
    }
    definition::Checked checked(graph);
    return checked.Extend(node);
}

// Writes `text` to `path` as a new file, as cp does: an error of close() is
// where empiricd refuses a change.
inline void Write(const std::filesystem::path& path, const std::string& text) {
    const int fd = ::open(path.c_str(), O_WRONLY | O_CREAT | O_EXCL, 0644);
    if (fd < 0) {
        throw std::runtime_error(path.string() + ": " + std::strerror(errno));
    }
    const char* data = text.data();
    size_t left = text.size();
    int error = 0;
    while (left > 0) {
        const ssize_t n = ::write(fd, data, left);
        if (n < 0) {
            error = errno;
            break;
        }
        data += n;
        left -= static_cast<size_t>(n);
    }
    if (::close(fd) != 0 && error == 0) {
        error = errno;
    }
    if (error != 0) {
        throw std::runtime_error(
            path.string() + ": empiricd refused it: " + std::strerror(error) +
            "; the graph changed after the check, see the log of empiricd " +
            "(empiric mount status)"
        );
    }
}

} // namespace mk

inline void EmpiricNodeMk(CLI::App& node) {
    CLI::App* command = node.add_subcommand(
        "mk",
        "make a node file from its op, inputs and attributes, checked as empiricd\n"
        "checks it: a refused node prints why and writes nothing"
    );
    auto file = std::make_shared<std::string>();
    auto op = std::make_shared<std::string>();
    auto inputs = std::make_shared<std::vector<std::string>>();
    auto attrs = std::make_shared<std::vector<std::string>>();
    auto device = std::make_shared<std::string>();
    auto dry_run = std::make_shared<bool>(false);
    command->add_option("node", *file, "the node file to make, such as nodes/z.pbtxt")
        ->type_name("<node>")
        ->required();
    command->add_option("op", *op, "the op of the node, such as AddN")
        ->type_name("<op>")
        ->required();
    command->add_option("-i,--input", *inputs, "an input, in order: x, x:1, ^x for a control input")
        ->type_name("<input>");
    command
        ->add_option(
            "-a,--attr",
            *attrs,
            "an attribute, name=value: T=float, shape='[? 3]', value='[1 2]',\n"
            "or an AttrValue in braces; a type such as T is inferred from the inputs"
        )
        ->type_name("<name=value>");
    command->add_option("-d,--device", *device, "the device of the node")->type_name("<device>");
    command->add_flag("-n,--dry-run", *dry_run, "check the node and print its text, write nothing");
    command->callback([file, op, inputs, attrs, device, dry_run] {
        namespace fs = std::filesystem;
        const fs::path path = fs::absolute(*file).lexically_normal();
        const client::NodeFile located = client::Locate(path);
        if (located.location.kind != layout::Kind::kNode || !located.location.function.empty()) {
            throw std::runtime_error(*file + ": not a node of nodes/");
        }
        if (fs::exists(path)) {
            throw std::runtime_error(*file + ": the node exists; empiric node set changes it");
        }
        if (!fs::is_directory(path.parent_path())) {
            throw std::runtime_error(
                *file + ": no scope " + fs::path(*file).parent_path().string() +
                "; mkdir -p makes it"
            );
        }
        tensorflow::NodeDef def;
        try {
            def = mk::Build(located.location.name, *op, *inputs, *attrs, *device);
        } catch (const std::invalid_argument& error) {
            throw CLI::ValidationError(error.what());
        }
        const tensorflow::NodeDef checked = mk::Check(client::ReadGraph(located.root), def);
        const std::string text = layout::kShebang + definition::NodeText(checked);
        if (*dry_run) {
            std::fputs(text.c_str(), stdout);
            return;
        }
        mk::Write(path, text);
    });
}

} // namespace empiric
