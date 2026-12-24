// The file of a graph read: text if its name ends in .pbtxt, parsed as
// graph.pbtxt, so the lines of # above a node are its comment, and binary
// otherwise, where the comment is the attribute. A node without times gets the
// time of the file when it is shown (Graph::loaded), not 1970.

#pragma once

#include <string>

#include "cmd/empiricd/inner/graph/graph.h"
#include "inner/definition/text_parser.h"

namespace empiric::cmd::empiricd::inner::graph {

    class Loader {
      public:
        // `parser` must outlive the loader.
        explicit Loader(const ::empiric::inner::definition::TextParser& parser)
            : parser_(parser) {}

        // Whether the file at `path` is of text.
        static bool IsText(const std::string& path);

        // Reads the GraphDef in `path` into graph.def and makes its indexes;
        // graph.loaded and graph.changed are the time of the file. Throws
        // std::runtime_error that names the file, for text as
        // <file>:<line>:<column>: <message>; a binary file that is not a GraphDef,
        // such as a saved_model.pb, is refused.
        void Load(Graph& graph, const std::string& path) const;

      private:
        const ::empiric::inner::definition::TextParser& parser_;
    };

}
