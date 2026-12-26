// The part of a graph that some of its nodes need. TensorFlow takes a graph
// whole or not at all, so a run of the part goes well beside a node that is
// broken, or not finished yet.

#pragma once

#include <set>
#include <string>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::inner::graph {

    class PartExtractor {
      public:
        // The nodes `starts` of `def`, all they name, by inputs, control inputs and
        // colocations, and so on, with the functions these call, all in the order
        // of `def`. A name of no node is left out: whoever takes the part tells of
        // it.
        tensorflow::GraphDef Extract(
            const tensorflow::GraphDef& def,
            const std::set<std::string>& starts
        ) const;

        // The same with the functions that the nodes of `callers` call too, which
        // are not in the part.
        tensorflow::GraphDef Extract(
            const tensorflow::GraphDef& def,
            const std::set<std::string>& starts,
            const tensorflow::GraphDef& callers
        ) const;

        // No nodes: the function `name` of `def`, with those that it calls.
        tensorflow::GraphDef ExtractFunction(
            const tensorflow::GraphDef& def,
            const std::string& name
        ) const;

      private:
        // Adds to `part` the functions of `def` that the nodes of `callers` call, as
        // an op or in an attribute, and those that these call, with their gradients.
        static void AddFunctions(
            const tensorflow::GraphDef& def,
            const tensorflow::GraphDef& callers,
            tensorflow::GraphDef& part
        );
    };

}
