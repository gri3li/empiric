// The graph written to its file, in the format Loader reads, the times of the
// nodes too: a saved .pbtxt is the text of graph.pbtxt with them. Atomic: a
// temporary file next to it, on the disk, then a rename, so the file always has the old
// graph or the new one. The graph is saved only after a change.

#pragma once

#include <optional>
#include <string>

#include "cmd/empiricd/inner/graph/file_stamp.h"
#include "inner/definition/text_formatter.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiricd::inner::graph {

    class Saver {
      public:
        // `formatter` must outlive the saver.
        explicit Saver(const ::empiric::inner::definition::TextFormatter& formatter)
            : formatter_(formatter) {}

        // Writes `def` to `path` in place of the version `expected`, none for no file,
        // and gives the new one. None if another program has changed the file since:
        // then nothing is written. A change in the instant between that look and the
        // rename is lost. Throws std::runtime_error.
        std::optional<FileStamp> Save(
            const tensorflow::GraphDef& def,
            const std::string& path,
            const std::optional<FileStamp>& expected
        ) const;

      private:
        const ::empiric::inner::definition::TextFormatter& formatter_;
    };

}
