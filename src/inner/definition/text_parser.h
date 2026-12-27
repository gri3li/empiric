// The text of the files of a graph, as TextFormatter writes it, parsed. Each
// method throws std::invalid_argument, "line:column: message", with the first
// error of protobuf. The comments of a text, its lines of #, are not kept.

#pragma once

#include <string>
#include <string_view>

#include "google/protobuf/message.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::inner::definition {

    class TextParser {
      public:
        // A node from its text: `node { ... }`, as TextFormatter::Node() gives, or
        // the fields of a NodeDef alone, as printf 'op: "NoOp"' writes them. A text
        // whose first word is node has one node and nothing else.
        tensorflow::NodeDef Node(const std::string& text) const;

        // A FunctionDef from its text, as TextFormatter::Message() gives it.
        tensorflow::FunctionDef Function(const std::string& text) const;

        // A graph from its text.
        tensorflow::GraphDef Graph(const std::string& text) const;

      private:
        // The first error of the parser of protobuf.
        class FirstError;

        static void Parse(const std::string& text, google::protobuf::Message& message);

        static std::string_view TrimLeft(std::string_view line);

        // The first word of a text, past its comments and blank lines.
        static std::string_view FirstWord(std::string_view text);
    };

}
