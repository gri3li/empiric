#include "inner/op/signature_formatter.h"

#include <algorithm>
#include <cstddef>
#include <string>

#include "tensorflow/core/framework/types.h"

namespace empiric::inner::op {

    std::string SignatureFormatter::ArgType(const tensorflow::OpDef::ArgDef& arg) const {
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

    std::string SignatureFormatter::Signature(const tensorflow::OpDef& signature) const {
        const auto args = [this](const auto& list) {
            std::string text;
            for (const auto& arg : list) {
                text += (text.empty() ? "" : ", ") + arg.name() + ": " + ArgType(arg);
            }

            return text;
        };

        return "(" + args(signature.input_arg()) + ") -> " + args(signature.output_arg());
    }

    std::string SignatureFormatter::Args(
        const google::protobuf::RepeatedPtrField<tensorflow::OpDef::ArgDef>& args
    ) const {
        std::string text;
        for (int i = 0; i < args.size(); ++i) {
            if (i > 0) {
                text += colorizer_.Colorize(text::Colorizer::Role::kNone, ",") + " ";
            }
            text += args[i].name();
            text += ": ";
            text += colorizer_.Colorize(text::Colorizer::Role::kValue, ArgType(args[i]));
        }

        return text;
    }

    std::string SignatureFormatter::Head(
        const std::string& name,
        const tensorflow::OpDef& signature
    ) const {
        std::string text = colorizer_.Colorize(text::Colorizer::Role::kTitle, name) +
            colorizer_.Colorize(text::Colorizer::Role::kNone, "(") + Args(signature.input_arg()) +
            colorizer_.Colorize(text::Colorizer::Role::kNone, ")") + " " +
            colorizer_.Colorize(text::Colorizer::Role::kNone, "->") + " " +
            Args(signature.output_arg()) + "\n";
        if (!signature.summary().empty()) {
            text += "\n" + Indented(signature.summary(), "  ");
        }
        if (!signature.description().empty()) {
            text += "\n" + Indented(signature.description(), "  ");
        }

        return text;
    }

    std::string SignatureFormatter::Indented(const std::string& text, const std::string& indent) {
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

}
