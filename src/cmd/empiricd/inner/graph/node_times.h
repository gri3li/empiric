// When the nodes of a graph were last changed, in nanoseconds since the epoch,
// as a file system has the times of files. They are in memory only: a graph has
// none, so a node has one from its first change in this mount until the end of it.

#pragma once

#include <cstdint>
#include <map>
#include <optional>
#include <string>
#include <utility>

#include "google/protobuf/repeated_ptr_field.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiricd::inner::graph {

    class NodeTimes {
      public:
        // The time now.
        static int64_t Now();

        // The time of the node `name` of the graph, or of the body of `function`;
        // none if it has not changed.
        std::optional<int64_t> Find(const std::string& name, const std::string& function) const;

        void Set(const std::string& name, const std::string& function, int64_t time);

        // Follows a change of the graph from `before` to `next` at `now`: a node that
        // is new, renamed or not the same has `now`, the others keep theirs.
        void Update(
            const tensorflow::GraphDef& before,
            const tensorflow::GraphDef& next,
            int64_t now
        );

      private:
        using Nodes = google::protobuf::RepeatedPtrField<tensorflow::NodeDef>;
        // By the function, "" for the graph, and the name of the node.
        using Times = std::map<std::pair<std::string, std::string>, int64_t>;

        // The bytes of `node`, the same for the same node.
        static std::string Content(const tensorflow::NodeDef& node);

        // Adds to `times` those of the nodes of one area.
        void UpdateArea(
            const Nodes& before,
            const Nodes& next,
            const std::string& function,
            int64_t now,
            Times& times
        ) const;

        Times times_;
    };

}
