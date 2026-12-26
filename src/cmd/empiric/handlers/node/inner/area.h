// The nodes of an area of a mount, the graph or the body of a function: their
// fields, and how their files are printed.
//
//   name    y              the name of the node in its area
//   op      Mul
//   type    float          of output 0, "-" for none (OutputFormatter::Type())
//   shape   -              of its attribute shape (OutputFormatter::Shape())
//   device  -
//   file    nodes/y.pbtxt  as the path was given: relative or absolute; of
//                          --field only, not of the block of node show
//   comment y is x times w the lines of # at the top of its file, of many
//           lines; --field gives the first

#pragma once

#include <filesystem>
#include <map>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/output_formatter.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class Area {
      public:
        // The fields of a node, in the order of its block.
        static const std::vector<std::string> kFields;

        // `def` is the area, as of AreaExtractor::Extract(); `relative` prints paths relative to
        // the current directory, as inner::client::PathFormatter.
        Area(
            tensorflow::GraphDef def,
            std::filesystem::path root,
            std::string function,
            bool relative,
            const OutputFormatter& outputs,
            const inner::client::PathFormatter& paths
        );
        // `outputs` and `paths` must outlive the area.

        // Not copied: it points into its own graph.
        Area(const Area&) = delete;
        Area(Area&&) = default;
        Area& operator=(const Area&) = delete;
        Area& operator=(Area&&) = default;
        ~Area() = default;

        const tensorflow::GraphDef& Def() const { return def_; }

        bool Has(const std::string& name) const { return nodes_.contains(name); }

        const tensorflow::NodeDef& Node(const std::string& name) const { return *nodes_.at(name); }

        // The file of the node `name`: nodes/y.pbtxt.
        std::string File(const std::string& name) const;

        // The value of `field` of the node `name`, "-" for none, and for all but
        // the name and the file of one that only an input names. A comment may have
        // many lines.
        std::string Value(const std::string& name, const std::string& field) const;

        // The values of `fields` of the node `name`, apart by a tab, as --field prints
        // them: a line, with the first line of a comment.
        std::string Values(const std::string& name, const std::vector<std::string>& fields) const;

      private:
        tensorflow::GraphDef def_;
        std::filesystem::path root_;
        std::string function_;
        bool relative_;
        const OutputFormatter* outputs_;
        const inner::client::PathFormatter* paths_;
        std::map<std::string, const tensorflow::NodeDef*> nodes_;
    };

}
