#include "definition/text.h"

#include <algorithm>
#include <array>
#include <cstddef>
#include <numeric>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "definition/times.h"
#include "google/protobuf/descriptor.h"
#include "google/protobuf/io/tokenizer.h"
#include "google/protobuf/text_format.h"

namespace empiric::definition {

const char kComment[] = "_comment";

namespace {

using google::protobuf::FieldDescriptor;
using google::protobuf::Message;
using google::protobuf::Reflection;
using google::protobuf::TextFormat;
using tensorflow::GraphDef;
using tensorflow::NodeDef;

// A message goes on one line when the line, with its indent, has no more.
constexpr size_t kWidth = 80;

// Whether `text` is UTF-8: each character a lead byte and as many bytes
// 10xxxxxx as it gives, in its shortest form, not a surrogate, at most
// U+10FFFF.
bool IsUtf8(std::string_view text) {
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

// A string or bytes field as TextFormat writes it, but text in UTF-8, such as
// Russian, stays as it is instead of octal escapes, so a comment or a
// description reads in a diff. Bytes that are not UTF-8, such as a binary
// string of a tensor, are escaped all, as before, so the file stays UTF-8.
// It escapes by itself: the PrintBytes of the base calls PrintString, which
// would come back here.
class Utf8ValuePrinter : public TextFormat::FastFieldValuePrinter {
public:
    void
    PrintString(const std::string& value, TextFormat::BaseTextGenerator* generator) const override {
        generator->PrintString(Quoted(value));
    }

    void
    PrintBytes(const std::string& value, TextFormat::BaseTextGenerator* generator) const override {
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

// The printer of the files: UTF-8 as it is, on one line if asked.
TextFormat::Printer MakePrinter(bool single_line) {
    TextFormat::Printer printer;
    printer.SetDefaultFieldValuePrinter(new Utf8ValuePrinter);
    printer.SetSingleLineMode(single_line);
    return printer;
}

// The first error of the parser, as "line:column: message", counted from 1.
class FirstError : public google::protobuf::io::ErrorCollector {
public:
    void RecordError(
        int line,
        google::protobuf::io::ColumnNumber column,
        absl::string_view message
    ) override {
        if (text.empty()) {
            text = std::to_string(line + 1) + ":" + std::to_string(column + 1) + ": " +
                std::string(message);
        }
    }

    std::string text;
};

// Parses `text` into `message`, with the places of its fields if asked.
// Throws std::invalid_argument with the first error.
void Parse(
    const std::string& text,
    google::protobuf::Message& message,
    TextFormat::ParseInfoTree* locations = nullptr
) {
    FirstError error;
    TextFormat::Parser parser;
    parser.RecordErrorsTo(&error);
    parser.WriteLocationsTo(locations);
    if (!parser.ParseFromString(text, &message)) {
        throw std::invalid_argument(
            error.text.empty()
                ? "not a " + std::string(message.GetTypeName()) + " in the text format"
                : error.text
        );
    }
}

std::vector<std::string_view> Lines(std::string_view text) {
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

std::string_view TrimLeft(std::string_view line) {
    const size_t start = line.find_first_not_of(" \t\r");
    return start == std::string_view::npos ? std::string_view() : line.substr(start);
}

// The text of a line of comment, "# text": without the # and one space.
std::string_view CommentOf(std::string_view line) {
    line = TrimLeft(line);
    line.remove_prefix(1);
    if (!line.empty() && line.front() == ' ') {
        line.remove_prefix(1);
    }
    while (!line.empty() && line.back() == '\r') {
        line.remove_suffix(1);
    }
    return line;
}

bool IsComment(std::string_view line) {
    return TrimLeft(line).starts_with('#');
}

bool HasComment(const NodeDef& node) {
    const auto it = node.attr().find(kComment);
    return it != node.attr().end() && it->second.value_case() == tensorflow::AttrValue::kS;
}

// The comment of a node as lines of #, each after `pad`; "" with none.
std::string CommentLines(const NodeDef& node, const std::string& pad = "") {
    if (!HasComment(node)) {
        return "";
    }
    std::string text;
    for (const std::string_view line : Lines(node.attr().at(kComment).s())) {
        text.append(pad).append(line.empty() ? "#" : "# ").append(line).append("\n");
    }
    return text;
}

// The node without its times.
NodeDef Untimed(const NodeDef& node) {
    NodeDef untimed = node;
    untimed.mutable_attr()->erase(kBirthTime);
    untimed.mutable_attr()->erase(kModifyTime);
    untimed.mutable_attr()->erase(kChangeTime);
    return untimed;
}

// The node without its comment, which is shown as lines of #, and without
// its times unless `times`.
NodeDef Shown(const NodeDef& node, bool times) {
    NodeDef shown = times ? node : Untimed(node);
    if (HasComment(shown)) {
        shown.mutable_attr()->erase(kComment);
    }
    return shown;
}

// A message on one line, without braces: "key: \"T\" value { type: DT_FLOAT }".
std::string OneLine(const Message& message) {
    static const TextFormat::Printer printer = MakePrinter(true);
    std::string text;
    printer.PrintToString(message, &text);
    while (!text.empty() && text.back() == ' ') {
        text.pop_back();
    }
    return text;
}

// Whether the entry `a` of a map comes before `b`, by key, as TextFormat
// orders them.
bool KeyLess(const Message& a, const Message& b) {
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

// The fields of `message`, one per line at `indent`, in the order of
// TextFormat. A message field is on one line if it fits in kWidth; if not, it
// is open, and the same holds for its fields. A node, such as one of a body,
// is as in a graph: its comment as lines of # above it, and always open.
void AppendFields(const Message& message, size_t indent, std::string& text) {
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
            const Message& value = field->is_repeated()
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

// A node, always open: "node {", its fields, "}".
std::string NodeBlock(const NodeDef& node, bool times = false) {
    std::string text = "node {\n";
    AppendFields(Shown(node, times), 2, text);
    return text + "}\n";
}

// The first word of a text, past its comments and blank lines.
std::string_view FirstWord(std::string_view text) {
    for (const std::string_view line : Lines(text)) {
        const std::string_view trimmed = TrimLeft(line);
        if (!trimmed.empty() && !trimmed.starts_with('#')) {
            return trimmed.substr(0, trimmed.find_first_of(" \t\r{:"));
        }
    }
    return {};
}

void SetComment(NodeDef& node, const std::vector<std::string_view>& lines) {
    if (lines.empty()) {
        return;
    }
    std::string comment(lines.front());
    for (size_t i = 1; i < lines.size(); ++i) {
        comment.append("\n").append(lines[i]);
    }
    (*node.mutable_attr())[kComment].set_s(comment);
}

} // namespace

std::string MessageText(const google::protobuf::Message& message) {
    std::string text;
    AppendFields(message, 0, text);
    return text;
}

std::string NodeText(const NodeDef& node) {
    return CommentLines(node) + NodeBlock(node);
}

tensorflow::FunctionDef ParseFunction(const std::string& text) {
    tensorflow::FunctionDef function;
    Parse(text, function);
    return function;
}

NodeDef ParseNode(const std::string& text) {
    NodeDef node;
    // NodeDef has no field `node`: a text that starts with it is a GraphDef.
    if (FirstWord(text) == "node") {
        GraphDef def;
        Parse(text, def);
        if (def.node_size() != 1 || def.has_library() || def.has_versions()) {
            throw std::invalid_argument("a node file has one node and nothing else");
        }
        node.Swap(def.mutable_node(0));
    } else {
        Parse(text, node);
    }
    std::vector<std::string_view> comment;
    const std::vector<std::string_view> lines = Lines(text);
    for (size_t i = 0; i < lines.size(); ++i) {
        if (i == 0 && lines[i].starts_with("#!")) {
            continue; // the shebang
        }
        if (IsComment(lines[i])) {
            comment.push_back(CommentOf(lines[i]));
        } else if (!TrimLeft(lines[i]).empty()) {
            break;
        }
    }
    SetComment(node, comment);
    return node;
}

std::string GraphText(const GraphDef& def, bool times) {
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

GraphDef ParseGraph(const std::string& text) {
    GraphDef def;
    TextFormat::ParseInfoTree locations;
    Parse(text, def, &locations);
    const std::vector<std::string_view> lines = Lines(text);
    // The lines of # right above the line `line` of a node, its comment. A
    // node with none keeps its _comment, as written in an older file.
    const auto comment_above = [&](int line, NodeDef& node) {
        if (line < 0) {
            return;
        }
        int first = line;
        while (first > 0 && static_cast<size_t>(first - 1) < lines.size() &&
               IsComment(lines[first - 1])) {
            --first;
        }
        std::vector<std::string_view> comment;
        for (int j = first; j < line; ++j) {
            comment.push_back(CommentOf(lines[j]));
        }
        SetComment(node, comment);
    };
    const FieldDescriptor* node_field = GraphDef::descriptor()->FindFieldByName("node");
    for (int i = 0; i < def.node_size(); ++i) {
        comment_above(locations.GetLocation(node_field, i).line, *def.mutable_node(i));
    }
    // The nodes of the bodies: library { function { node_def { } } }.
    const FieldDescriptor* library_field = GraphDef::descriptor()->FindFieldByName("library");
    const FieldDescriptor* function_field =
        tensorflow::FunctionDefLibrary::descriptor()->FindFieldByName("function");
    const FieldDescriptor* node_def_field =
        tensorflow::FunctionDef::descriptor()->FindFieldByName("node_def");
    const TextFormat::ParseInfoTree* library = locations.GetTreeForNested(library_field, -1);
    for (int f = 0; library != nullptr && f < def.library().function_size(); ++f) {
        const TextFormat::ParseInfoTree* function = library->GetTreeForNested(function_field, f);
        tensorflow::FunctionDef& body = *def.mutable_library()->mutable_function(f);
        for (int k = 0; function != nullptr && k < body.node_def_size(); ++k) {
            comment_above(function->GetLocation(node_def_field, k).line, *body.mutable_node_def(k));
        }
    }
    return def;
}

} // namespace empiric::definition
