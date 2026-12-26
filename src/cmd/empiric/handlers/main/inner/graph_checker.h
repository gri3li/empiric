// The check of a whole graph that tells all that is wrong with it, each by its
// node, where TensorFlow stops at the first error and may not name the node.

#pragma once

#include <string>
#include <vector>

#include "inner/definition/completer.h"
#include "inner/definition/function_checker.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::main {

    class GraphChecker {
      public:
        // `completer` and `function_checker` must outlive the checker.
        GraphChecker(
            const ::empiric::inner::definition::Completer& completer,
            const ::empiric::inner::definition::FunctionChecker& function_checker
        )
            : completer_(completer)
            , function_checker_(function_checker) {}

        struct Problem {
            std::string function; // whose body the node is of, "" for the graph
            std::string node; // "" for one of the graph or of the function
            std::string message;
        };

        // The problems of the graph, then of each function, in the order of `def`;
        // none if TensorFlow accepts it. An attribute that its op has not got is one
        // too, though TensorFlow ignores it. One that the inputs tell may be
        // missing, as a run fills it in. A node that takes a broken one is no
        // problem of its own. What only TensorFlow finds, such as shapes that do
        // not fit and cycles, is looked for once there is nothing else.
        std::vector<Problem> Check(const tensorflow::GraphDef& def) const;

      private:
        // The nodes of the graph, or of one body, while they are checked.
        class Nodes;

        // What TensorFlow says of the functions, or else of the graph.
        std::vector<Problem> CheckWhole(const tensorflow::GraphDef& def) const;

        // `message` without `prefix`, which tells what the problem tells.
        static std::string Without(const std::string& prefix, const std::string& message);

        const ::empiric::inner::definition::Completer& completer_;
        const ::empiric::inner::definition::FunctionChecker& function_checker_;
    };

}
