// The times of the nodes (inner::definition::Times) after a change of a graph,
// set as a file system sets those of files. Rewriting the same text changes no
// times, and writing times by hand sets them.

#pragma once

#include <cstdint>
#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiricd::inner::graph {

    class Stamper {
      public:
        // Sets the times of the nodes of `next`, the graph after a change of
        // `before`. By the name of a node:
        //   - in `before`, the same but for its times: it keeps those of `before`,
        //     unless it has its own _mtime, as set by utimens: then it keeps it and
        //     its _ctime is `now`;
        //   - in `before`, changed: _mtime and _ctime are `now`, _btime is kept;
        //   - not in `before`, with an _mtime: renamed, it keeps its times, and its
        //     _ctime is `now`;
        //   - not in `before`, without: new, all three are `now`.
        // So for the nodes of the body of each function, by the name of the
        // function and of the node: a function renamed is new, and its nodes, which
        // have an _mtime, keep their times.
        void Stamp(
            tensorflow::GraphDef& next,
            const tensorflow::GraphDef& before,
            int64_t now
        ) const;

      private:
        // The bytes of `node` without its times, the same for the same node.
        static std::string Content(const tensorflow::NodeDef& node);

        // The time `name` of `node`, if it has it.
        static const tensorflow::AttrValue* Find(const tensorflow::NodeDef& node, const char* name);

        static void Set(tensorflow::NodeDef& node, const char* name, int64_t time);

        // The time `name` of `from` in `to`, or none if `from` has none.
        static void Copy(
            tensorflow::NodeDef& to,
            const tensorflow::NodeDef& from,
            const char* name
        );

        // Stamps `nodes`, of an area after a change, by `before`, of that area
        // before.
        template <class Next, class Before>
        static void StampArea(Next& nodes, const Before& before, int64_t now);
    };

}
