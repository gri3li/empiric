// Nodes on stdout as empiric node show prints them, one after another: the
// block of the fields of a node, then its trees, an empty line between nodes;
// or, with --field, a line of values per node, each node once.

#pragma once

#include <set>
#include <string>
#include <vector>

#include "cmd/empiric/node/inner/node_area.h"
#include "cmd/empiric/node/inner/node_tree_builder.h"
#include "components/text_colorizer.h"

namespace empiric {

class NodeDetailsPrinter {
public:
    struct Options {
        std::set<std::string> parts; // of NodeTreeBuilder::kParts; none for all
        int depth = 1; // levels of a tree, -1 for all
        std::vector<std::string> fields; // of --field
    };

    // `builder` and `colorizer` must outlive the printer.
    NodeDetailsPrinter(
        const NodeTreeBuilder& builder,
        const TextColorizer& colorizer,
        Options options
    );

    // Prints the node `name` of `area`; the nodes of `fed` have a value.
    void Print(const NodeArea& area, const std::string& name, const std::set<std::string>& fed);

private:
    // With --field: a line for each node of the parts given, else for the node
    // itself.
    void
    PrintValues(const NodeArea& area, const std::string& name, const std::set<std::string>& fed);

    // A line of the block of fields, "op      Mul".
    std::string Field(const std::string& field, const std::string& value) const;

    // A line of a tree: the file, then the op, type and shape.
    std::string TreeLine(const NodeArea& area, const NodeTreeBuilder::Line& line) const;

    // The op, type and shape of a node, each in its color.
    std::string Summary(const NodeArea& area, const std::string& name) const;

    const NodeTreeBuilder& builder_;
    const TextColorizer& colorizer_;
    Options options_;
    std::set<std::string> printed_; // the lines of --field
    bool first_ = true; // no block yet
};

} // namespace empiric
