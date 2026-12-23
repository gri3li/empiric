// The tags of the events of a graph, read from the files of its logdir, as
// empiric board inspect lists them.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/handlers/board/inner/graph_reader.h"
#include "events/read.h"

namespace empiric::cmd::empiric::handlers::board {

class TagReader {
public:
    // `graphs` must outlive the reader.
    explicit TagReader(const GraphReader& graphs)
        : graphs_(graphs) {}

    // Which tags to keep; empty keeps all.
    struct Filter {
        std::vector<std::string> runs;
        std::vector<std::string> tags;
    };

    // The tags that `filter` keeps of the graph `name`, the target of a mount
    // or its source. Throws std::runtime_error when the graph has no events,
    // or `filter` keeps none of them.
    std::vector<events::Tag> Read(const std::string& name, const Filter& filter) const;

private:
    const GraphReader& graphs_;
};

} // namespace empiric::cmd::empiric::handlers::board
