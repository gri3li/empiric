// The times of the nodes after a change of a graph (inner::definition::Times).

#pragma once

#include <cstdint>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::definition {

// The time now, in nanoseconds since the epoch.
int64_t Now();

// Sets the times of the nodes of `next`, the graph after a change of
// `before`, as a file system sets those of files. By the name of a node:
//   - in `before`, the same but for its times: it keeps those of `before`,
//     unless it has its own _mtime, as set by utimens: then it keeps it and
//     its _ctime is `now`;
//   - in `before`, changed: _mtime and _ctime are `now`, _btime is kept;
//   - not in `before`, with an _mtime: renamed, it keeps its times, and its
//     _ctime is `now`;
//   - not in `before`, without: new, all three are `now`.
// So for the nodes of the body of each function, by the name of the function
// and of the node: a function renamed is new, and its nodes, which have an
// _mtime, keep their times.
void Stamp(tensorflow::GraphDef& next, const tensorflow::GraphDef& before, int64_t now);

} // namespace empiric::definition
