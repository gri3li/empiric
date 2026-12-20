#include "definition/text.h"

#include <algorithm>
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

// The comment of a node as lines of #; "" with none.
std::string CommentLines(const NodeDef& node) {
    if (!HasComment(node)) {
        return "";
    }
    std::string text;
    for (const std::string_view line : Lines(node.attr().at(kComment).s())) {
        text.append(line.empty() ? "#" : "# ").append(line).append("\n");
    }
    return text;
}

// The node without its comment, which is shown as lines of #, and without
// its times unless `times`.
NodeDef Shown(const NodeDef& node, bool times) {
    NodeDef shown = node;
    if (HasComment(shown)) {
        shown.mutable_attr()->erase(kComment);
    }
    if (!times) {
        shown.mutable_attr()->erase(kBirthTime);
        shown.mutable_attr()->erase(kModifyTime);
        shown.mutable_attr()->erase(kChangeTime);
    }
    return shown;
}

// A message on one line, without braces: "key: \"T\" value { type: DT_FLOAT }".
std::string OneLine(const Message& message) {
    static const TextFormat::Printer printer = [] {
        TextFormat::Printer one_line;
        one_line.SetSingleLineMode(true);
        return one_line;
    }();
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
// is open, and the same holds for its fields.
void AppendFields(const Message& message, size_t indent, std::string& text) {
    static const TextFormat::Printer printer;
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
        // graph with none, which would make one.
        for (tensorflow::FunctionDef& function : *rest.mutable_library()->mutable_function()) {
            for (NodeDef& node : *function.mutable_node_def()) {
                node = Shown(node, false);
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
    const google::protobuf::FieldDescriptor* field =
        GraphDef::descriptor()->FindFieldByName("node");
    const std::vector<std::string_view> lines = Lines(text);
    for (int i = 0; i < def.node_size(); ++i) {
        const int line = locations.GetLocation(field, i).line;
        int first = line;
        while (first > 0 && static_cast<size_t>(first - 1) < lines.size() &&
               IsComment(lines[first - 1])) {
            --first;
        }
        std::vector<std::string_view> comment;
        for (int j = first; j < line; ++j) {
            comment.push_back(CommentOf(lines[j]));
        }
        SetComment(*def.mutable_node(i), comment);
    }
    return def;
}

} // namespace empiric::definition
