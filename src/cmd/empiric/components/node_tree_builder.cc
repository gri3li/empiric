#include "cmd/empiric/components/node_tree_builder.h"

#include <map>

namespace empiric {
namespace {

using Edges = std::map<std::string, std::vector<walk::Edge>>;

// The lines below `name` by `edges`, depth first, each node opened once:
// `opened` has those shown. `depth` is the levels to show, -1 for all.
void Draw(
    const Edges& edges,
    const std::string& name,
    const std::set<std::string>& fed,
    int depth,
    int level,
    const std::string& lead,
    std::set<std::string>& opened,
    std::vector<NodeTreeBuilder::Line>& lines
) {
    const std::vector<walk::Edge>& below = edges.at(name);
    for (size_t i = 0; i < below.size(); ++i) {
        const bool last = i + 1 == below.size();
        NodeTreeBuilder::Line line{lead + (last ? "└─ " : "├─ "), below[i]};
        const std::string& to = below[i].node;
        line.again = !opened.insert(to).second;
        line.fed = !line.again && fed.contains(to);
        const bool open = !line.again && !line.fed && !edges.at(to).empty();
        line.more = open && depth >= 0 && level + 1 >= depth;
        lines.push_back(line);
        if (open && !line.more) {
            Draw(edges, to, fed, depth, level + 1, lead + (last ? "   " : "│  "), opened, lines);
        }
    }
}

} // namespace

const std::vector<std::string> NodeTreeBuilder::kParts = {"inputs", "consumers", "feeds"};

std::vector<NodeTreeBuilder::Line> NodeTreeBuilder::Build(
    const NodeArea& area,
    const std::string& part,
    const std::string& name,
    const std::set<std::string>& fed,
    int depth
) const {
    std::vector<Line> lines;
    if (part == "feeds") {
        const std::vector<const tensorflow::NodeDef*> feeds = walk::Feeds(area.Def(), {name}, fed);
        for (size_t i = 0; i < feeds.size(); ++i) {
            lines.push_back({i + 1 == feeds.size() ? "└─ " : "├─ ", {feeds[i]->name(), "", ""}});
        }
        return lines;
    }
    const bool consumers = part == "consumers";
    std::set<std::string> opened = {name};
    Draw(
        walk::Edges(area.Def(), consumers),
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

} // namespace empiric
