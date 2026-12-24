// The trees of a node, as node show draws them: its inputs, its consumers and
// the placeholders a run of it needs, a line for each node.

#pragma once

#include <set>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/area.h"
#include "cmd/empiric/handlers/node/inner/edge_builder.h"
#include "cmd/empiric/handlers/node/inner/feed_builder.h"

namespace empiric::cmd::empiric::handlers::node {

    class TreeBuilder {
      public:
        // `edges` and `feeds` must outlive the builder.
        TreeBuilder(const EdgeBuilder& edges, const FeedBuilder& feeds)
            : edges_(edges)
            , feeds_(feeds) {}

        // A line of a part: what goes before the node, the edge to it, and what
        // goes after: (↑) for a node shown before, (fed) for one of --input, … for
        // one with more below than --level shows.
        struct Line {
            std::string lead;
            EdgeBuilder::Edge edge;
            bool again = false;
            bool fed = false;
            bool more = false;
        };

        // The parts of a node, in their order: "inputs", "consumers", "feeds".
        static const std::vector<std::string> kParts;

        // The lines of the part `part` of the node `name`, depth first, each node
        // opened once. `depth` is the levels to show, -1 for all; the nodes of
        // `fed` are not gone through.
        std::vector<Line> Build(
            const Area& area,
            const std::string& part,
            const std::string& name,
            const std::set<std::string>& fed,
            int depth
        ) const;

      private:
        using Edges = std::map<std::string, std::vector<EdgeBuilder::Edge>>;

        // The lines below `name` by `edges`, depth first, each node opened once:
        // `opened` has those shown. `depth` is the levels to show, -1 for all.
        static void Draw(
            const Edges& edges,
            const std::string& name,
            const std::set<std::string>& fed,
            int depth,
            int level,
            const std::string& lead,
            std::set<std::string>& opened,
            std::vector<TreeBuilder::Line>& lines
        );

        const EdgeBuilder& edges_;
        const FeedBuilder& feeds_;
    };

}
