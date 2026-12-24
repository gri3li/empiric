// The graph written to its file, in the format Loader reads, the times of the
// nodes too: a saved .pbtxt is the text of graph.pbtxt with them. Atomic: a
// temporary file next to it, then a rename, so the file always has the old
// graph or the new one. The graph is saved only after a change.

#pragma once

#include <string>

#include "inner/definition/text_formatter.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiricd::inner::graph {

    class Saver {
      public:
        // `formatter` must outlive the saver.
        explicit Saver(const ::empiric::inner::definition::TextFormatter& formatter)
            : formatter_(formatter) {}

        // `def` without its temporary nodes, those of nodes/tmp/: the graph as it
        // is saved, and as TensorBoard shows it. No other node takes them
        // (inner::definition::Validator).
        static tensorflow::GraphDef Persistent(const tensorflow::GraphDef& def);

        // Writes `def` to `path`. Throws std::runtime_error.
        void Save(const tensorflow::GraphDef& def, const std::string& path) const;

      private:
        const ::empiric::inner::definition::TextFormatter& formatter_;
    };

}
