#include "inner/definition/text_parser.h"

#include <stdexcept>

#include "google/protobuf/io/tokenizer.h"
#include "google/protobuf/text_format.h"
#include "inner/definition/text_formatter.h"

namespace empiric::inner::definition {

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

        return node;
    }

    tensorflow::FunctionDef TextParser::Function(const std::string& text) const {
        tensorflow::FunctionDef function;
        Parse(text, function);

        return function;
    }

    GraphDef TextParser::Graph(const std::string& text) const {
        GraphDef def;
        Parse(text, def);

        return def;
    }

    void TextParser::Parse(const std::string& text, google::protobuf::Message& message) {
        FirstError error;
        TextFormat::Parser parser;
        parser.RecordErrorsTo(&error);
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

    std::string_view TextParser::FirstWord(std::string_view text) {
        for (const std::string_view line : TextFormatter::Lines(text)) {
            const std::string_view trimmed = TrimLeft(line);
            if (!trimmed.empty() && !trimmed.starts_with('#')) {
                return trimmed.substr(0, trimmed.find_first_of(" \t\r{:"));
            }
        }

        return {};
    }

}
