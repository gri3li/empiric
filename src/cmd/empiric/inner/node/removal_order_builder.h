// The order in which the nodes of an area are removed: each after all that
// refer to it, by an input, a control input or a colocation, as empiricd
// counts them for a removal.

#pragma once

#include <functional>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::inner::node {

    class RemovalOrderBuilder {
      public:
        using Nodes = google::protobuf::RepeatedPtrField<tensorflow::NodeDef>;

        // The file of a node, to name it in an error.
        using Path = std::function<std::string(const std::string&)>;

        // The nodes of `nodes` to remove, in order: `names`, with `recursive` those
        // that refer to them too. An input of `arguments`, in a body, is no node.
        // Throws std::runtime_error for a node that others refer to, without
        // `recursive`, or that is in a cycle.
        std::vector<std::string> Build(
            const Nodes& nodes,
            const std::set<std::string>& arguments,
            const std::vector<std::string>& names,
            bool recursive,
            const Path& path
        ) const;

      private:
        // The names of the nodes that refer to each node of `nodes`, as empiricd
        // counts them for a removal: an input, a control input, a colocation. In the
        // order of the area, each once. An input of `arguments`, in a body, is none.
        static std::map<std::string, std::vector<std::string>> Users(
            const RemovalOrderBuilder::Nodes& nodes,
            const std::set<std::string>& arguments
        );
    };

}
