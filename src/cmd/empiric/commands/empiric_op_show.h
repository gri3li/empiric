// empiric op show [--raw] <Op>: one op of TensorFlow, as `node mk`
// needs it: its signature, its summary and description when TensorFlow has
// them, its attributes with their types, allowed values and defaults, the
// devices of its kernels, and an example of `empiric node mk`:
//
//   MatMul(a: T, b: T) -> product: T
//
//   kernels CPU
//
//   attrs
//     T           type, one of bfloat16 half float ...
//     transpose_a bool = false
//
//   example
//     empiric node mk nodes/matmul.pbtxt MatMul --input a --input b
//
// The same form as node show: its fields, a name and a value, then its
// parts, each a heading on a line of its own.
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
#include <string_view>
#include <vector>

#include "components/op_registry.h"
#include "definition/text.h"
#include "style/style.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"
#include "tensorflow/core/framework/types.h"

namespace empiric {

// What only empiric op show uses.
namespace op_show {

// `text` painted on stdout as `role`.
inline std::string Paint(style::Role role, std::string_view text) {
    return style::Paint(style::Stream::kOut, role, text);
}

// A text on one line: its line breaks as spaces.
inline std::string OneLine(std::string text) {
    std::replace(text.begin(), text.end(), '\n', ' ');
    return text;
}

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

// The arguments as `a: T, b: T`: each a label and a value, the name as it is
// and the type painted, the commas faint.
inline std::string Args(const google::protobuf::RepeatedPtrField<tensorflow::OpDef::ArgDef>& args) {
    std::string text;
    for (int i = 0; i < args.size(); ++i) {
        if (i > 0) {
            text += Paint(style::Role::kNone, ",") + " ";
        }
        text += args[i].name();
        text += ": ";
        text += Paint(style::Role::kValue, ArgType(args[i]));
    }
    return text;
}

// A value of an attribute, as --attr takes it where it can: float, 2, true,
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
    return "{ " + OneLine(definition::MessageText(value)) + "}";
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

// A command of `node mk` that makes a node of the op: an --input for each
// input, an --attr for each attribute it needs and TensorFlow does not infer.
inline std::string Example(const tensorflow::OpDef& def) {
    std::string name = def.name();
    std::transform(name.begin(), name.end(), name.begin(), [](unsigned char c) {
        return static_cast<char>(std::tolower(c));
    });
    std::string text = "empiric node mk nodes/" + name + ".pbtxt " + def.name();
    for (const tensorflow::OpDef::ArgDef& arg : def.input_arg()) {
        text += " --input " + arg.name();
        if (!arg.number_attr().empty() || !arg.type_list_attr().empty()) {
            text += " --input ...";
        }
    }
    const std::vector<std::string> inferred = attr::Inferred(def);
    for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
        if (!attr.has_default_value() &&
            std::find(inferred.begin(), inferred.end(), attr.name()) == inferred.end()) {
            text += " --attr " + attr.name() + "=<" + attr.type() + ">";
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

// The text of the op. With --color, its name bold, the title of all; the
// labels, kernels and attributes, the names of the arguments, and the parts
// as they are; each value painted, the types of the arguments too, the kernels too, but none, red. The example is a command to copy,
// as is; --raw is data, never painted.
inline std::string Text(const OpRegistry& registry, const tensorflow::OpDef& def) {
    // The signature: the op bold, the title of all, its arguments, and what
    // only draws it, ( ) and ->, faint.
    std::string text = Paint(style::Role::kTitle, def.name()) + Paint(style::Role::kNone, "(") +
        Args(def.input_arg()) + Paint(style::Role::kNone, ")") + " " +
        Paint(style::Role::kNone, "->") + " " + Args(def.output_arg()) + "\n";
    if (!def.summary().empty()) {
        text += "\n" + Indented(def.summary(), "  ");
    }
    if (!def.description().empty()) {
        text += "\n" + Indented(def.description(), "  ");
    }
    // Its fields, as the block of node show: a label, as it is, in a column
    // as wide as the longest and a space, and a value.
    std::string devices;
    for (const std::string& device : registry.Devices(def.name())) {
        devices += devices.empty() ? device : ", " + device;
    }
    text += "\n" + style::Label("kernels", 8) +
        (devices.empty() ? Paint(style::Role::kBad, "none: a server of empiricd does not run it")
                         : Paint(style::Role::kValue, devices)) +
        "\n";
    // Then its parts, as those of node show: a heading on a line of its own,
    // - for none.
    text += "\nattrs\n";
    size_t width = 0;
    for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
        width = std::max(width, attr.name().size());
    }
    for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
        text += "  " + style::Label(attr.name(), width + 1) +
            Paint(style::Role::kValue, AttrText(attr)) + "\n";
    }
    if (def.attr_size() == 0) {
        text += Paint(style::Role::kNone, "-") + "\n";
    }
    text += "\nexample\n  " + Example(def) + "\n";
    return text;
}

} // namespace op_show

inline CLI::App* EmpiricOpShow(CLI::App& group) {
    CLI::App* command = group.add_subcommand(
        "show",
        "Print one op of TensorFlow: its inputs, outputs, attributes, kernels and an example of "
        "node mk"
    );
    // The values live as long as the command: its callback holds them.
    auto op = std::make_shared<std::string>();
    auto raw = std::make_shared<bool>(false);
    command->add_option("op", *op, "The name of the op, such as MatMul")
        ->type_name("<Op>")
        ->required();
    command->add_flag("--raw", *raw, "Print its OpDef in the text format of protobuf instead");
    command->callback([op, raw] {
        const OpRegistry registry;

        const tensorflow::OpDef def = registry.Get(*op);
        const std::string text = *raw ? definition::MessageText(def) : op_show::Text(registry, def);
        std::fputs(text.c_str(), stdout);
    });
    return command;
}

} // namespace empiric
