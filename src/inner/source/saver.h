// The graph written to its file, in the format Loader reads, the times of the
// nodes too: a saved .pbtxt is TextFormatter::Graph() with them. Atomic: a
// temporary file next to it, on the disk, then a rename, so the file always has the old
// graph or the new one. The graph is saved only after a change.

#pragma once

#include <optional>
#include <string>

#include "inner/definition/text_formatter.h"
#include "inner/source/stamp.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::inner::source {

    class Saver {
      public:
        // `formatter` must outlive the saver.
        explicit Saver(const definition::TextFormatter& formatter)
            : formatter_(formatter) {}

        // Writes `def` to `path` in place of the version `expected`, none for no file,
        // and gives the new one. None if another program has changed the file since:
        // then nothing is written. A change in the instant between that look and the
        // rename is lost. Throws std::runtime_error.
        std::optional<Stamp> Save(
            const tensorflow::GraphDef& def,
            const std::string& path,
            const std::optional<Stamp>& expected
        ) const;

      private:
        const definition::TextFormatter& formatter_;
    };

}
