// The text of the files of a graph, as TextFormatter writes it, parsed. Each
// method throws std::invalid_argument, "line:column: message", with the first
// error of protobuf. A comment of the text that is not of a node is lost.

#pragma once

#include <string>
#include <string_view>
#include <vector>

#include "google/protobuf/message.h"
#include "google/protobuf/text_format.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::inner::definition {

    class TextParser {
      public:
        // A node from its text: `node { ... }`, as TextFormatter::Node() gives, or
        // the fields of a NodeDef alone, as printf 'op: "NoOp"' writes them. A text
        // whose first word is node has one node and nothing else. The lines of # at
        // the top, after a shebang, are its comment; with none, the node has the
        // _comment of the text, if any.
        tensorflow::NodeDef Node(const std::string& text) const;

        // A FunctionDef from its text, as TextFormatter::Message() gives it.
        tensorflow::FunctionDef Function(const std::string& text) const;

        // A graph from its text. The lines of # right above `node {`, and above
        // `node_def {` for a node of a body, are the comment of that node; a blank
        // line parts them from it, as for a comment of the whole file, which is not
        // kept. A node with none keeps a _comment written as an attribute.
        tensorflow::GraphDef Graph(const std::string& text) const;

      private:
        // The first error of the parser of protobuf.
        class FirstError;

        // Parses `text` into `message`, with the places of its fields if asked.
        static void Parse(
            const std::string& text,
            google::protobuf::Message& message,
            google::protobuf::TextFormat::ParseInfoTree* locations = nullptr
        );

        static std::string_view TrimLeft(std::string_view line);

        // The text of a line of comment, "# text": without the # and one space.
        static std::string_view CommentOf(std::string_view line);

        static bool IsComment(std::string_view line);

        // The first word of a text, past its comments and blank lines.
        static std::string_view FirstWord(std::string_view text);

        static void SetComment(
            tensorflow::NodeDef& node,
            const std::vector<std::string_view>& lines
        );
    };

}
