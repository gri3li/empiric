// The edges between the nodes of a graph.

#pragma once

#include <map>
#include <string>
#include <vector>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class EdgeBuilder {
      public:
        // An edge from a node: the node it goes to, and what goes around its name:
        // ^ before a control input, :1 after an input of output 1.
        struct Edge {
            std::string node;
            std::string before;
            std::string after;
        };

        // The edges of each node of `def`: its inputs, in their order, or with
        // `consumers` the nodes that take it, a control input too, each once, in
        // the order of the graph. Every node is there, with none too.
        std::map<std::string, std::vector<Edge>> Build(
            const tensorflow::GraphDef& def,
            bool consumers
        ) const;
    };

}
