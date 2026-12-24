#include "cmd/empiric/handlers/node/inner/tree_builder.h"

#include <map>

namespace empiric::cmd::empiric::handlers::node {

    const std::vector<std::string> TreeBuilder::kParts = {"inputs", "consumers", "feeds"};

    std::vector<TreeBuilder::Line> TreeBuilder::Build(
        const Area& area,
        const std::string& part,
        const std::string& name,
        const std::set<std::string>& fed,
        int depth
    ) const {
        std::vector<Line> lines;
        if (part == "feeds") {
            const std::vector<const tensorflow::NodeDef*> feeds = feeds_.Build(
                area.Def(),
                {name},
                fed
            );
            for (size_t i = 0; i < feeds.size(); ++i) {
                lines.push_back(
                    {i + 1 == feeds.size() ? "└─ " : "├─ ", {feeds[i]->name(), "", ""}}
                );
            }

            return lines;
        }
        const bool consumers = part == "consumers";
        std::set<std::string> opened = {name};
        Draw(
            edges_.Build(area.Def(), consumers),
            name,
            consumers ? std::set<std::string>() : fed,
            depth,
            0,
            "",
            opened,
            lines
        );

        return lines;
    }

    void TreeBuilder::Draw(
        const Edges& edges,
        const std::string& name,
        const std::set<std::string>& fed,
        int depth,
        int level,
        const std::string& lead,
        std::set<std::string>& opened,
        std::vector<TreeBuilder::Line>& lines
    ) {
        const std::vector<EdgeBuilder::Edge>& below = edges.at(name);
        for (size_t i = 0; i < below.size(); ++i) {
            const bool last = i + 1 == below.size();
            TreeBuilder::Line line{lead + (last ? "└─ " : "├─ "), below[i]};
            const std::string& to = below[i].node;
            line.again = !opened.insert(to).second;
            line.fed = !line.again && fed.contains(to);
            const bool open = !line.again && !line.fed && !edges.at(to).empty();
            line.more = open && depth >= 0 && level + 1 >= depth;
            lines.push_back(line);
            if (open && !line.more) {
                Draw(
                    edges,
                    to,
                    fed,
                    depth,
                    level + 1,
                    lead + (last ? "   " : "│  "),
                    opened,
                    lines
                );
            }
        }
    }

}
