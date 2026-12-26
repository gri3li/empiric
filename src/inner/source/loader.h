// The file of a graph read: text if its name ends in .pbtxt, in the format of
// TextFormatter::Graph(), so the lines of # above a node are its comment, and
// binary otherwise, where the comment is the attribute.

#pragma once

#include <string>

#include "inner/definition/text_parser.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::inner::source {

    class Loader {
      public:
        // `parser` must outlive the loader.
        explicit Loader(const definition::TextParser& parser)
            : parser_(parser) {}

        // Whether the file at `path` is of text.
        static bool IsText(const std::string& path);

        // The GraphDef in `path`. Throws std::runtime_error that names the file, for
        // text as <file>:<line>:<column>: <message>; a binary file that is not a
        // GraphDef, such as a saved_model.pb, is refused.
        tensorflow::GraphDef Load(const std::string& path) const;

      private:
        const definition::TextParser& parser_;
    };

}
