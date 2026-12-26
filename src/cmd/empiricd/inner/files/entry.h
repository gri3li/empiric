// An entry of the tree of a mount: a directory or a file.

#pragma once

#include <cstdint>
#include <string>
#include <sys/stat.h>
#include <vector>

namespace empiric::cmd::empiricd::inner::files {

    struct Entry {
        mode_t mode;
        std::string content; // the text of a file
        std::vector<std::string> names; // in a directory, when asked for
        // In nanoseconds since the epoch: of a node, its own (inner::definition::Times);
        // of .empiric/graph.pb and of a directory, the last change of the graph; of what
        // is not of the graph, such as .empiric/server, the time of the file of the
        // graph.
        int64_t mtime = 0;
        int64_t ctime = 0;
    };

}
