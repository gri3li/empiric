#include "cmd/empiric/handlers/op/inner/attr_formatter.h"

#include <algorithm>
#include <cstdint>
#include <cstdio>
#include <string>
#include <vector>

#include "inner/definition/text_formatter.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::cmd::empiric::handlers::op {

    std::string AttrFormatter::Value(const tensorflow::AttrValue& value) const {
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
        // Another one, such as a tensor: its text format, on one line.
        std::string message = text_formatter_.Message(value);
        std::replace(message.begin(), message.end(), '\n', ' ');

        return "{ " + message + "}";
    }

    std::string AttrFormatter::Definition(const tensorflow::OpDef::AttrDef& def) const {
        std::string text = def.type();
        if (def.has_allowed_values()) {
            const tensorflow::AttrValue& allowed = def.allowed_values();
            std::string items = Value(allowed);
            if (items.starts_with('[') && items.ends_with(']')) {
                items = items.substr(1, items.size() - 2);
            }
            text += ", one of " + items;
        }
        if (def.has_minimum()) {
            text += ", >= " + std::to_string(def.minimum());
        }
        if (def.has_default_value()) {
            text += " = " + Value(def.default_value());
        }

        return text;
    }

}
