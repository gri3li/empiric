// empiric reference op [--raw] <Op>: one op of TensorFlow, as `node mk`
// needs it: its signature, its summary and description when TensorFlow has
// them, its attributes with their types, allowed values and defaults, the
// devices of its kernels, and an example of `empiric node mk`:
//
//   MatMul(a: T, b: T) -> product: T
//
//   attrs:
//     T            type, one of bfloat16 half float ...
//     transpose_a  bool = false
//   kernels: CPU
//   example:
//     empiric node mk nodes/matmul.pbtxt MatMul -i a -i b
//
// An op TensorFlow does not know is an error with the names near it, as of
// `node mk`. --raw prints its OpDef in the text format instead.

#pragma once

#include <CLI/CLI.hpp>
#include <algorithm>
#include <cctype>
#include <cstdio>
#include <memory>
#include <string>
#include <vector>

#include "attr/attr.h"
#include "definition/text.h"
#include "empiric_reference_ops.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"
#include "tensorflow/core/framework/types.h"

namespace empiric {

// What only empiric reference op uses.
namespace reference_op {

// The type of an argument: T, float, N * T, a list Tlist, ref T.
inline std::string ArgType(const tensorflow::OpDef::ArgDef& arg) {
    std::string type;
    if (!arg.type_list_attr().empty()) {
        type = arg.type_list_attr();
    } else if (!arg.type_attr().empty()) {
        type = arg.type_attr();
    } else {
        type = tensorflow::DataTypeString(arg.type());
    }
    if (!arg.number_attr().empty()) {
        type = arg.number_attr() + " * " + type;
    }
    return arg.is_ref() ? "ref " + type : type;
}

// The arguments as `a: T, b: T`.
inline std::string Args(const google::protobuf::RepeatedPtrField<tensorflow::OpDef::ArgDef>& args) {
    std::string text;
    for (const tensorflow::OpDef::ArgDef& arg : args) {
        if (!text.empty()) {
            text += ", ";
        }
        text += arg.name();
        text += ": ";
        text += ArgType(arg);
    }
    return text;
}

// A value of an attribute, as -a takes it where it can: float, 2, true,
// "SAME", [1 2], [? 3].
inline std::string ValueText(const tensorflow::AttrValue& value) {
    switch (value.value_case()) {
        case tensorflow::AttrValue::kType:
            return tensorflow::DataTypeString(value.type());
        case tensorflow::AttrValue::kB:
            return value.b() ? "true" : "false";
        case tensorflow::AttrValue::kI:
            return std::to_string(value.i());
        case tensorflow::AttrValue::kF: {
            char text[32];
            std::snprintf(text, sizeof text, "%g", static_cast<double>(value.f()));
            return text;
        }
        case tensorflow::AttrValue::kS:
            return "\"" + value.s() + "\"";
        case tensorflow::AttrValue::kShape: {
            if (value.shape().unknown_rank()) {
                return "?";
            }
            std::string text = "[";
            for (const tensorflow::TensorShapeProto::Dim& dim : value.shape().dim()) {
                text += text.size() > 1 ? " " : "";
                text += dim.size() < 0 ? std::string("?") : std::to_string(dim.size());
            }
            return text + "]";
        }
        case tensorflow::AttrValue::kList: {
            const tensorflow::AttrValue::ListValue& list = value.list();
            std::vector<std::string> items;
            for (const int type : list.type()) {
                items.push_back(
                    tensorflow::DataTypeString(static_cast<tensorflow::DataType>(type))
                );
            }
            for (const int64_t i : list.i()) {
                items.push_back(std::to_string(i));
            }
            for (const std::string& s : list.s()) {
                items.push_back("\"" + s + "\"");
            }
            if (items.empty() && list.ByteSizeLong() > 0) {
                break;
            }
            std::string text = "[";
            for (const std::string& item : items) {
                text += text.size() > 1 ? " " : "";
                text += item;
            }
            return text + "]";
        }
        default:
            break;
    }
    return "{ " + reference::OneLine(definition::MessageText(value)) + "}";
}

// The text of an attribute after its name: its type, what it may be, its
// default.
inline std::string AttrText(const tensorflow::OpDef::AttrDef& def) {
    std::string text = def.type();
    if (def.has_allowed_values()) {
        const tensorflow::AttrValue& allowed = def.allowed_values();
        std::string items = ValueText(allowed);
        if (items.starts_with('[') && items.ends_with(']')) {
            items = items.substr(1, items.size() - 2);
        }
        text += ", one of " + items;
    }
    if (def.has_minimum()) {
        text += ", >= " + std::to_string(def.minimum());
    }
    if (def.has_default_value()) {
        text += " = " + ValueText(def.default_value());
    }
    return text;
}

// A command of `node mk` that makes a node of the op: an -i for each input,
// an -a for each attribute it needs and TensorFlow does not infer.
inline std::string Example(const tensorflow::OpDef& def) {
    std::string name = def.name();
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    std::string text = "empiric node mk nodes/" + name + ".pbtxt " + def.name();
    for (const tensorflow::OpDef::ArgDef& arg : def.input_arg()) {
        text += " -i " + arg.name();
        if (!arg.number_attr().empty() || !arg.type_list_attr().empty()) {
            text += " -i ...";
        }
    }
    const std::vector<std::string> inferred = attr::Inferred(def);
    for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
        if (!attr.has_default_value() &&
            std::find(inferred.begin(), inferred.end(), attr.name()) == inferred.end()) {
            text += " -a " + attr.name() + "=<" + attr.type() + ">";
        }
    }
    return text;
}

// A text with each line after `indent`.
inline std::string Indented(const std::string& text, const std::string& indent) {
    std::string out;
    size_t start = 0;
    while (start <= text.size()) {
        const size_t end = std::min(text.find('\n', start), text.size());
        const std::string line = text.substr(start, end - start);
        out += line.empty() ? "\n" : indent + line + "\n";
        start = end + 1;
    }
    return out;
}

inline std::string Text(const tensorflow::OpDef& def) {
    std::string text =
        def.name() + "(" + Args(def.input_arg()) + ") -> " + Args(def.output_arg()) + "\n";
    if (!def.summary().empty()) {
        text += "\n" + Indented(def.summary(), "  ");
    }
    if (!def.description().empty()) {
        text += "\n" + Indented(def.description(), "  ");
    }
    if (def.attr_size() > 0) {
        size_t width = 0;
        for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
            width = std::max(width, attr.name().size());
        }
        text += "\nattrs:\n";
        for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
            text += "  " + attr.name() + std::string(width - attr.name().size() + 2, ' ') +
                AttrText(attr) + "\n";
        }
    } else {
        text += "\n";
    }
    std::string devices;
    for (const std::string& device : attr::Devices(def.name())) {
        devices += devices.empty() ? device : ", " + device;
    }
    text +=
        "kernels: " + (devices.empty() ? "none: a server of empiricd does not run it" : devices) +
        "\n";
    text += "example:\n  " + Example(def) + "\n";
    return text;
}

} // namespace reference_op

inline CLI::App* EmpiricReferenceOp(CLI::App& reference) {
    CLI::App* command = reference.add_subcommand(
        "op",
        "one op of TensorFlow: its inputs and outputs, attributes, kernels,\n"
        "and an example of empiric node mk"
    );
    // The values live as long as the command: its callback holds them.
    auto op = std::make_shared<std::string>();
    auto raw = std::make_shared<bool>(false);
    command->add_option("op", *op, "the name of the op, such as MatMul")
        ->type_name("<Op>")
        ->required();
    command->add_flag("--raw", *raw, "its OpDef in the text format of protobuf instead");
    command->callback([op, raw] {
        const tensorflow::OpDef def = attr::OpDefOf(*op);
        const std::string text = *raw ? definition::MessageText(def) : reference_op::Text(def);
        std::fputs(text.c_str(), stdout);
    });
    return command;
}

} // namespace empiric
