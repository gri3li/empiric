#include "inner/definition/text_parser.h"

#include <stdexcept>

#include "google/protobuf/descriptor.h"
#include "google/protobuf/io/tokenizer.h"
#include "inner/definition/text_formatter.h"

namespace empiric::inner::definition {

    using google::protobuf::FieldDescriptor;
    using google::protobuf::TextFormat;
    using tensorflow::GraphDef;
    using tensorflow::NodeDef;

    class TextParser::FirstError : public google::protobuf::io::ErrorCollector {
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

    NodeDef TextParser::Node(const std::string& text) const {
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
        const std::vector<std::string_view> lines = TextFormatter::Lines(text);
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

    tensorflow::FunctionDef TextParser::Function(const std::string& text) const {
        tensorflow::FunctionDef function;
        Parse(text, function);

        return function;
    }

    GraphDef TextParser::Graph(const std::string& text) const {
        GraphDef def;
        TextFormat::ParseInfoTree locations;
        Parse(text, def, &locations);
        const std::vector<std::string_view> lines = TextFormatter::Lines(text);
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
            const TextFormat::ParseInfoTree* function = library->GetTreeForNested(
                function_field,
                f
            );
            tensorflow::FunctionDef& body = *def.mutable_library()->mutable_function(f);
            for (int k = 0; function != nullptr && k < body.node_def_size(); ++k) {
                comment_above(
                    function->GetLocation(node_def_field, k).line,
                    *body.mutable_node_def(k)
                );
            }
        }

        return def;
    }

    void TextParser::Parse(
        const std::string& text,
        google::protobuf::Message& message,
        TextFormat::ParseInfoTree* locations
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

    std::string_view TextParser::TrimLeft(std::string_view line) {
        const size_t start = line.find_first_not_of(" \t\r");

        return start == std::string_view::npos ? std::string_view() : line.substr(start);
    }

    std::string_view TextParser::CommentOf(std::string_view line) {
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

    bool TextParser::IsComment(std::string_view line) {
        return TrimLeft(line).starts_with('#');
    }

    std::string_view TextParser::FirstWord(std::string_view text) {
        for (const std::string_view line : TextFormatter::Lines(text)) {
            const std::string_view trimmed = TrimLeft(line);
            if (!trimmed.empty() && !trimmed.starts_with('#')) {
                return trimmed.substr(0, trimmed.find_first_of(" \t\r{:"));
            }
        }

        return {};
    }

    void TextParser::SetComment(NodeDef& node, const std::vector<std::string_view>& lines) {
        if (lines.empty()) {
            return;
        }
        std::string comment(lines.front());
        for (size_t i = 1; i < lines.size(); ++i) {
            comment.append("\n").append(lines[i]);
        }
        (*node.mutable_attr())[TextFormatter::kComment].set_s(comment);
    }

}
