// The times of a node, as a file has them: when it was made, its text last
// changed, and the node itself last changed, a rename too. They are attributes
// of the node, so they go with it, and are saved in the file of the graph:
// _btime, _mtime, _ctime, an int each, in nanoseconds since the epoch.
// TensorFlow does not check an attribute that starts with _. The text of a node
// or of graph.pbtxt in a mount does not show them (TextFormatter).

#pragma once

#include <cstdint>
#include <string>

#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::inner::definition {

    struct Times {
        static constexpr const char* kBirthTime = "_btime";
        static constexpr const char* kModifyTime = "_mtime";
        static constexpr const char* kChangeTime = "_ctime";

        // The time now, in nanoseconds since the epoch.
        static int64_t Now();

        // Whether `name` is the name of one of the times.
        static bool IsName(const std::string& name);

        // The times of `node`; `fallback` for each it has not, such as a node of a
        // graph made elsewhere.
        static Times Of(const tensorflow::NodeDef& node, int64_t fallback);

        // Takes the times out of `node`, such as to compare two nodes.
        static void Remove(tensorflow::NodeDef& node);

        int64_t birth;
        int64_t modify;
        int64_t change;
    };

}
