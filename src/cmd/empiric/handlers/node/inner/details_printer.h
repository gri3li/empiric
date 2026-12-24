// Nodes on stdout as empiric node show prints them, one after another: the
// block of the fields of a node, then its trees, an empty line between nodes;
// or, with --field, a line of values per node, each node once.

#pragma once

#include <set>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/area.h"
#include "cmd/empiric/handlers/node/inner/output_formatter.h"
#include "cmd/empiric/handlers/node/inner/tree_builder.h"
#include "inner/text/colorizer.h"

namespace empiric::cmd::empiric::handlers::node {

    class DetailsPrinter {
      public:
        struct Options {
            std::set<std::string> parts; // of TreeBuilder::kParts; none for all
            int depth = 1; // levels of a tree, -1 for all
            std::vector<std::string> fields; // of --field
        };

        // What it takes must outlive the printer.
        DetailsPrinter(
            const TreeBuilder& builder,
            const OutputFormatter& outputs,
            const ::empiric::inner::text::Colorizer& colorizer,
            Options options
        );

        // Prints the node `name` of `area`; the nodes of `fed` have a value.
        void Print(const Area& area, const std::string& name, const std::set<std::string>& fed);

      private:
        using Role = ::empiric::inner::text::Colorizer::Role;

        // A value of many lines, a comment, under the column of the values of the
        // block: each line past the first after 8 spaces, an empty one empty.
        static std::string Indent(const std::string& value);

        // With --field: a line for each node of the parts given, else for the node
        // itself.
        void PrintValues(
            const Area& area,
            const std::string& name,
            const std::set<std::string>& fed
        );

        // A line of the block of fields, "op      Mul".
        std::string Field(const std::string& field, const std::string& value) const;

        // A line of a tree: the file, then the op, type and shape.
        std::string TreeLine(const Area& area, const TreeBuilder::Line& line) const;

        // The op, type and shape of a node, each in its color.
        std::string Summary(const Area& area, const std::string& name) const;

        const TreeBuilder& builder_;
        const OutputFormatter& outputs_;
        const ::empiric::inner::text::Colorizer& colorizer_;
        Options options_;
        std::set<std::string> printed_; // the lines of --field
        bool first_ = true; // no block yet
    };

}
