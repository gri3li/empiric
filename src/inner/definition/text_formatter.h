// The text of the files of a graph: a node, graph.pbtxt and the file of a
// function, in the protobuf text format laid out as a person would write it. A
// message goes on one line when the line, with its indent, fits in 80 columns,
//
//   attr { key: "T" value { type: DT_FLOAT } }
//
// otherwise it is open, and so on for its fields. A node is always open. In a
// graph a blank line follows each node. A long string, such as tensor_content,
// stays on one line. Fields are in the order of TextFormat: by number, map
// entries by key.
//
// A string or bytes value in UTF-8, such as a Russian comment, is written as it
// is, so it reads in a diff; only quotes, the backslash and control characters
// are escaped. One that is not UTF-8 is escaped in octal, as TextFormat does,
// so the file stays UTF-8. SetUseUtf8StringEscaping of TextFormat is not
// enough: it leaves bytes escaped, and a comment, AttrValue.s, is bytes.
//
// The comment of a node, its _comment attribute, which TensorFlow does not
// check, is lines of # above the node.

#pragma once

#include <cstddef>
#include <string>
#include <string_view>
#include <vector>

#include "google/protobuf/message.h"
#include "google/protobuf/text_format.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::inner::definition {

    class TextFormatter {
      public:
        // The attribute of a node that holds its comment, a string.
        static constexpr const char* kComment = "_comment";

        // The fields of a message in that format, such as a FunctionDef.
        std::string Message(const google::protobuf::Message& message) const;

        // A node, as in graph.pbtxt: its comment as lines of #, then
        // `node { ... }`; without its times (Times).
        std::string Node(const tensorflow::NodeDef& node) const;

        // A graph, the comment of each node right above it. The times of the nodes
        // are left out, as in Node(), unless `times`: so a save writes them, and a
        // mount shows none.
        std::string Graph(const tensorflow::GraphDef& def, bool times = false) const;

        // The lines of a text, without their line feeds.
        static std::vector<std::string_view> Lines(std::string_view text);

      private:
        // A string or bytes field as TextFormat writes it, but text in UTF-8 as it
        // is.
        class Utf8ValuePrinter;

        // A message goes on one line when the line, with its indent, has no more.
        static constexpr std::size_t kWidth = 80;

        // Whether `text` is UTF-8: each character a lead byte and as many bytes
        // 10xxxxxx as it gives, in its shortest form, not a surrogate, at most
        // U+10FFFF.
        static bool IsUtf8(std::string_view text);

        // The printer of the files: UTF-8 as it is, on one line if asked.
        static google::protobuf::TextFormat::Printer MakePrinter(bool single_line);

        static bool HasComment(const tensorflow::NodeDef& node);

        // The comment of a node as lines of #, each after `pad`; "" with none.
        static std::string CommentLines(
            const tensorflow::NodeDef& node,
            const std::string& pad = ""
        );

        // The node without its times.
        static tensorflow::NodeDef Untimed(const tensorflow::NodeDef& node);

        // The node without its comment, which is shown as lines of #, and without
        // its times unless `times`.
        static tensorflow::NodeDef Shown(const tensorflow::NodeDef& node, bool times);

        // A message on one line, without braces.
        static std::string OneLine(const google::protobuf::Message& message);

        // Whether the entry `a` of a map comes before `b`, by key.
        static bool KeyLess(const google::protobuf::Message& a, const google::protobuf::Message& b);

        // The fields of `message`, one per line at `indent`. A message field is on
        // one line if it fits; if not, it is open, and the same holds for its
        // fields. A node, such as one of a body, is as in a graph.
        static void AppendFields(
            const google::protobuf::Message& message,
            std::size_t indent,
            std::string& text
        );

        // A node, always open: "node {", its fields, "}".
        static std::string NodeBlock(const tensorflow::NodeDef& node, bool times = false);
    };

}
