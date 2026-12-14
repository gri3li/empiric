#include "definition/text.h"

#include <cstddef>
#include <stdexcept>
#include <string_view>
#include <vector>

#include "google/protobuf/io/tokenizer.h"
#include "google/protobuf/text_format.h"

namespace empiric::definition {

const char kComment[] = "_comment";

namespace {

using google::protobuf::TextFormat;
using tensorflow::GraphDef;
using tensorflow::NodeDef;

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

// The node without its comment, which is shown as lines of #.
NodeDef WithoutComment(const NodeDef& node) {
    NodeDef shown = node;
    if (HasComment(shown)) {
        shown.mutable_attr()->erase(kComment);
    }
    return shown;
}

std::string Print(const google::protobuf::Message& message) {
    std::string text;
    TextFormat::PrintToString(message, &text);
    return text;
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

std::string NodeText(const NodeDef& node) {
    return CommentLines(node) + Print(WithoutComment(node));
}

NodeDef ParseNode(const std::string& text) {
    NodeDef node;
    Parse(text, node);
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

std::string GraphText(const GraphDef& def) {
    std::string text;
    for (const NodeDef& node : def.node()) {
        text.append(CommentLines(node)).append("node {\n");
        const std::string body = Print(WithoutComment(node)); // the lines point into it
        for (const std::string_view line : Lines(body)) {
            text.append("  ").append(line).append("\n");
        }
        text.append("}\n");
    }
    GraphDef rest = def;
    rest.clear_node();
    return text + Print(rest);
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
