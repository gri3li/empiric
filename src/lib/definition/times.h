// The times of a node, as a file has them: when it was made, its text last
// changed, and the node itself last changed, a rename too. They are
// attributes of the node, so they go with it, and are saved in the file of the
// graph: _btime, _mtime, _ctime, an int each, in nanoseconds since the epoch.
// TensorFlow does not check an attribute that starts with _. The text of a
// node or of graph.pbtxt in a mount does not show them (text.h).

#pragma once

#include <cstdint>
#include <string>

#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::definition {

extern const char kBirthTime[]; // _btime
extern const char kModifyTime[]; // _mtime
extern const char kChangeTime[]; // _ctime

// Whether `name` is the name of one of the times.
bool IsTime(const std::string& name);

struct Times {
    int64_t birth;
    int64_t modify;
    int64_t change;
};

// The times of `node`; `fallback` for each it has not, such as a node of a
// graph made elsewhere.
Times TimesOf(const tensorflow::NodeDef& node, int64_t fallback);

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
