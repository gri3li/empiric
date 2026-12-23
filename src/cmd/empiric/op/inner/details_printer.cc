#include "cmd/empiric/op/inner/details_printer.h"

#include <algorithm>
#include <cctype>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "attr/attr.h"
#include "definition/text.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::cmd::empiric::op {
namespace {

// A text on one line: its line breaks as spaces.
std::string OneLine(std::string text) {
    std::replace(text.begin(), text.end(), '\n', ' ');
    return text;
}

// A value of an attribute, as --attr takes it where it can: float, 2, true,
// "SAME", [1 2], [? 3].
std::string ValueText(const tensorflow::AttrValue& value) {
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
std::string AttrText(const tensorflow::OpDef::AttrDef& def) {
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
std::string Example(const tensorflow::OpDef& def) {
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

} // namespace

void DetailsPrinter::Print(const std::string& name, const Options& options) const {
    const tensorflow::OpDef def = registry_.Get(name);
    const std::string text = options.raw ? definition::MessageText(def) : Text(def);
    std::fputs(text.c_str(), stdout);
}

std::string DetailsPrinter::Text(const tensorflow::OpDef& def) const {
    std::string text = formatter_.Head(def.name(), def);
    // Its fields, as the block of node show: a label, as it is, in a column
    // as wide as the longest and a space, and a value.
    std::string devices;
    for (const std::string& device : registry_.Devices(def.name())) {
        devices += devices.empty() ? device : ", " + device;
    }
    text += "\n" + colorizer_.Label("kernels", 8) +
        (devices.empty() ? colorizer_.Colorize(
                               TextColorizer::Role::kBad,
                               "none: a server of empiricd does not run it"
                           )
                         : colorizer_.Colorize(TextColorizer::Role::kValue, devices)) +
        "\n";
    // Then its parts, as those of node show: a heading on a line of its own,
    // - for none. The example is a command to copy, as is.
    text += "\nattrs\n";
    size_t width = 0;
    for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
        width = std::max(width, attr.name().size());
    }
    for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
        text += "  " + colorizer_.Label(attr.name(), width + 1) +
            colorizer_.Colorize(TextColorizer::Role::kValue, AttrText(attr)) + "\n";
    }
    if (def.attr_size() == 0) {
        text += colorizer_.Colorize(TextColorizer::Role::kNone, "-") + "\n";
    }
    text += "\nexample\n  " + Example(def) + "\n";
    return text;
}

} // namespace empiric::cmd::empiric::op
