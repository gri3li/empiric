#include "inner/definition/text_formatter.h"

#include <algorithm>
#include <array>
#include <numeric>

#include "google/protobuf/descriptor.h"
#include "inner/definition/times.h"

namespace empiric::inner::definition {

    using google::protobuf::FieldDescriptor;
    using google::protobuf::Reflection;
    using google::protobuf::TextFormat;
    using tensorflow::GraphDef;
    using tensorflow::NodeDef;

    // It escapes by itself: the PrintBytes of the base calls PrintString, which
    // would come back here.
    class TextFormatter::Utf8ValuePrinter : public TextFormat::FastFieldValuePrinter {
      public:
        void PrintString(
            const std::string& value,
            TextFormat::BaseTextGenerator* generator
        ) const override {
            generator->PrintString(Quoted(value));
        }

        void PrintBytes(
            const std::string& value,
            TextFormat::BaseTextGenerator* generator
        ) const override {
            generator->PrintString(Quoted(value));
        }

      private:
        // `value` in quotes: the quotes, the backslash and control characters
        // escaped, and the bytes past ASCII too unless `value` is UTF-8.
        static std::string Quoted(const std::string& value) {
            const bool utf8 = IsUtf8(value);
            std::string text = "\"";
            for (const char c : value) {
                const auto byte = static_cast<unsigned char>(c);
                switch (c) {
                    case '\n':
                        text += "\\n";
                        break;
                    case '\r':
                        text += "\\r";
                        break;
                    case '\t':
                        text += "\\t";
                        break;
                    case '"':
                        text += "\\\"";
                        break;
                    case '\'':
                        text += "\\'";
                        break;
                    case '\\':
                        text += "\\\\";
                        break;
                    default:
                        if (byte < 0x20 || byte == 0x7F || (byte >= 0x80 && !utf8)) {
                            text += '\\';
                            text += static_cast<char>('0' + (byte >> 6));
                            text += static_cast<char>('0' + ((byte >> 3) & 7));
                            text += static_cast<char>('0' + (byte & 7));
                        } else {
                            text += c;
                        }
                }
            }

            return text + '"';
        }
    };

    std::string TextFormatter::Message(const google::protobuf::Message& message) const {
        std::string text;
        AppendFields(message, 0, text);

        return text;
    }

    std::string TextFormatter::Node(const NodeDef& node) const {
        return CommentLines(node) + NodeBlock(node);
    }

    std::string TextFormatter::Graph(const GraphDef& def, bool times) const {
        std::string text;
        // A blank line parts the nodes, and the nodes from the rest.
        for (const NodeDef& node : def.node()) {
            if (!text.empty()) {
                text.append("\n");
            }
            text.append(CommentLines(node)).append(NodeBlock(node, times));
        }
        GraphDef rest = def;
        rest.clear_node();
        if (!times && rest.has_library()) {
            // The nodes of the bodies have them too; not mutable_library() of a
            // graph with none, which would make one. Their comments stay: the
            // fields of a node show them as lines of #.
            for (tensorflow::FunctionDef& function : *rest.mutable_library()->mutable_function()) {
                for (NodeDef& node : *function.mutable_node_def()) {
                    node = Untimed(node);
                }
            }
        }
        std::string tail;
        AppendFields(rest, 0, tail);
        if (!text.empty() && !tail.empty()) {
            text.append("\n");
        }

        return text + tail;
    }

    std::vector<std::string_view> TextFormatter::Lines(std::string_view text) {
        std::vector<std::string_view> lines;
        while (!text.empty()) {
            const size_t end = text.find('\n');
            lines.push_back(text.substr(0, end));
            if (end == std::string_view::npos) {
                break;
            }
            text.remove_prefix(end + 1);
        }

        return lines;
    }

    bool TextFormatter::IsUtf8(std::string_view text) {
        size_t i = 0;
        while (i < text.size()) {
            const auto lead = static_cast<unsigned char>(text[i]);
            size_t more = 0;
            if (lead < 0x80) {
                more = 0;
            } else if ((lead & 0xE0) == 0xC0) {
                more = 1;
            } else if ((lead & 0xF0) == 0xE0) {
                more = 2;
            } else if ((lead & 0xF8) == 0xF0) {
                more = 3;
            } else {
                return false;
            }
            if (i + more >= text.size() && more > 0) {
                return false;
            }
            // The bits of the lead byte, then six of each byte after it.
            char32_t code = lead & (0x7FU >> more);
            for (size_t k = 1; k <= more; ++k) {
                const auto next = static_cast<unsigned char>(text[i + k]);
                if ((next & 0xC0) != 0x80) {
                    return false;
                }
                code = (code << 6) | (next & 0x3FU);
            }
            constexpr std::array<char32_t, 4> kLeast = {0, 0x80, 0x800, 0x10000};
            if (code < kLeast[more] || code > 0x10FFFF || (code >= 0xD800 && code <= 0xDFFF)) {
                return false;
            }
            i += more + 1;
        }

        return true;
    }

    TextFormat::Printer TextFormatter::MakePrinter(bool single_line) {
        TextFormat::Printer printer;
        printer.SetDefaultFieldValuePrinter(new Utf8ValuePrinter);
        printer.SetSingleLineMode(single_line);

        return printer;
    }

    bool TextFormatter::HasComment(const NodeDef& node) {
        const auto it = node.attr().find(kComment);

        return it != node.attr().end() && it->second.value_case() == tensorflow::AttrValue::kS;
    }

    std::string TextFormatter::CommentLines(const NodeDef& node, const std::string& pad) {
        if (!HasComment(node)) {
            return "";
        }
        std::string text;
        for (const std::string_view line : Lines(node.attr().at(kComment).s())) {
            text.append(pad).append(line.empty() ? "#" : "# ").append(line).append("\n");
        }

        return text;
    }

    NodeDef TextFormatter::Untimed(const NodeDef& node) {
        NodeDef untimed = node;
        untimed.mutable_attr()->erase(Times::kBirthTime);
        untimed.mutable_attr()->erase(Times::kModifyTime);
        untimed.mutable_attr()->erase(Times::kChangeTime);

        return untimed;
    }

    NodeDef TextFormatter::Shown(const NodeDef& node, bool times) {
        NodeDef shown = times ? node : Untimed(node);
        if (HasComment(shown)) {
            shown.mutable_attr()->erase(kComment);
        }

        return shown;
    }

    std::string TextFormatter::OneLine(const google::protobuf::Message& message) {
        static const TextFormat::Printer printer = MakePrinter(true);
        std::string text;
        printer.PrintToString(message, &text);
        while (!text.empty() && text.back() == ' ') {
            text.pop_back();
        }

        return text;
    }

    bool TextFormatter::KeyLess(
        const google::protobuf::Message& a,
        const google::protobuf::Message& b
    ) {
        const FieldDescriptor* key = a.GetDescriptor()->map_key();
        const Reflection* reflection = a.GetReflection();
        switch (key->cpp_type()) {
            case FieldDescriptor::CPPTYPE_INT32:
                return reflection->GetInt32(a, key) < reflection->GetInt32(b, key);
            case FieldDescriptor::CPPTYPE_INT64:
                return reflection->GetInt64(a, key) < reflection->GetInt64(b, key);
            case FieldDescriptor::CPPTYPE_UINT32:
                return reflection->GetUInt32(a, key) < reflection->GetUInt32(b, key);
            case FieldDescriptor::CPPTYPE_UINT64:
                return reflection->GetUInt64(a, key) < reflection->GetUInt64(b, key);
            case FieldDescriptor::CPPTYPE_BOOL:
                return reflection->GetBool(a, key) < reflection->GetBool(b, key);
            default:
                return reflection->GetString(a, key) < reflection->GetString(b, key);
        }
    }

    void TextFormatter::AppendFields(
        const google::protobuf::Message& message,
        size_t indent,
        std::string& text
    ) {
        static const TextFormat::Printer printer = MakePrinter(false);
        const Reflection* reflection = message.GetReflection();
        std::vector<const FieldDescriptor*> fields;
        reflection->ListFields(message, &fields);
        const std::string pad(indent, ' ');
        for (const FieldDescriptor* field : fields) {
            const int count = field->is_repeated() ? reflection->FieldSize(message, field) : 1;
            std::vector<int> order(static_cast<size_t>(count));
            std::iota(order.begin(), order.end(), 0);
            if (field->is_map()) {
                std::stable_sort(order.begin(), order.end(), [&](int a, int b) {
                    return KeyLess(
                        reflection->GetRepeatedMessage(message, field, a),
                        reflection->GetRepeatedMessage(message, field, b)
                    );
                });
            }
            for (const int i : order) {
                const int index = field->is_repeated() ? i : -1;
                if (field->cpp_type() != FieldDescriptor::CPPTYPE_MESSAGE) {
                    std::string value;
                    printer.PrintFieldValueToString(message, field, index, &value);
                    text.append(pad).append(field->name()).append(": ").append(value).append("\n");
                    continue;
                }
                const google::protobuf::Message& value = field->is_repeated()
                    ? reflection->GetRepeatedMessage(message, field, i)
                    : reflection->GetMessage(message, field);
                if (const auto* node = dynamic_cast<const NodeDef*>(&value)) {
                    text.append(CommentLines(*node, pad)).append(pad).append(field->name());
                    text.append(" {\n");
                    AppendFields(Shown(*node, true), indent + 2, text);
                    text.append(pad).append("}\n");
                    continue;
                }
                const std::string inside = OneLine(value);
                const std::string line = pad + std::string(field->name()) +
                    (inside.empty() ? " { }" : " { " + inside + " }");
                if (line.size() <= kWidth) {
                    text.append(line).append("\n");
                    continue;
                }
                text.append(pad).append(field->name()).append(" {\n");
                AppendFields(value, indent + 2, text);
                text.append(pad).append("}\n");
            }
        }
    }

    std::string TextFormatter::NodeBlock(const NodeDef& node, bool times) {
        std::string text = "node {\n";
        AppendFields(Shown(node, times), 2, text);

        return text + "}\n";
    }

}
