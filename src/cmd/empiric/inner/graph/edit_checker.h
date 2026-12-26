// The check of an edit of a graph: what it breaks, and not what was broken
// before it elsewhere, so a graph that is not finished can be worked on.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/inner/graph/checker.h"
#include "cmd/empiric/inner/graph/part_extractor.h"
#include "cmd/empiric/inner/graph/problem.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::inner::graph {

    class EditChecker {
      public:
        // `checker` and `parts` must outlive it.
        EditChecker(const Checker& checker, const PartExtractor& parts)
            : checker_(checker)
            , parts_(parts) {}

        // The problems of `after`, which is `before` with the node `node` of the
        // body of `function`, "" for the graph, or with the function itself, for no
        // `node`, made or changed: all of what is edited, and of the rest those that
        // `before` has not got, such as of a node that takes it. What only
        // TensorFlow finds is of the whole graph when there is nothing else in it,
        // and otherwise of the part that the edited one needs.
        std::vector<Problem> Check(
            const tensorflow::GraphDef& before,
            const tensorflow::GraphDef& after,
            const std::string& function,
            const std::string& node
        ) const;

      private:
        // Those of `after` that are not in `before`.
        static std::vector<Problem> New(
            const std::vector<Problem>& before,
            const std::vector<Problem>& after
        );

        const Checker& checker_;
        const PartExtractor& parts_;
    };

}
