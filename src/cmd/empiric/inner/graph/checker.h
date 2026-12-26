// The check of a whole graph that tells all that is wrong with it, each by its
// node, where TensorFlow stops at the first error and may not name the node.

#pragma once

#include <string>
#include <vector>

#include "cmd/empiric/inner/graph/problem.h"
#include "inner/definition/completer.h"
#include "inner/definition/function_checker.h"
#include "inner/definition/node_checker.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::inner::graph {

    class Checker {
      public:
        // What it takes must outlive the checker.
        Checker(
            const ::empiric::inner::definition::Completer& completer,
            const ::empiric::inner::definition::FunctionChecker& function_checker,
            const ::empiric::inner::definition::NodeChecker& node_checker
        )
            : completer_(completer)
            , function_checker_(function_checker)
            , node_checker_(node_checker) {}

        // The problems of the graph, then of each function, in the order of `def`;
        // none if TensorFlow accepts it. What only TensorFlow finds is looked for
        // once there is nothing else.
        std::vector<Problem> Check(const tensorflow::GraphDef& def) const;

        // Those of the nodes and of what they name. An attribute that its op has not
        // got is one too, though TensorFlow ignores it. One that the inputs tell may
        // be missing, as a run fills it in. A node that takes a broken one is no
        // problem of its own.
        std::vector<Problem> Find(const tensorflow::GraphDef& def) const;

        // What TensorFlow says of the functions, or else of the graph, such as shapes
        // that do not fit and cycles: the first error of each.
        std::vector<Problem> FindWhole(const tensorflow::GraphDef& def) const;

      private:
        // The nodes of the graph, or of one body, while they are checked.
        class Nodes;

        // `message` without `prefix`, which tells what the problem tells.
        static std::string Without(const std::string& prefix, const std::string& message);

        const ::empiric::inner::definition::Completer& completer_;
        const ::empiric::inner::definition::FunctionChecker& function_checker_;
        const ::empiric::inner::definition::NodeChecker& node_checker_;
    };

}
