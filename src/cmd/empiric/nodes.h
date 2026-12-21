// A node of a mount as empiric node show prints it: its fields, and --field,
// which prints their values for a script.
//
//   name    y              the name of the node in its area
//   op      Mul
//   type    float          of output 0, "-" for none (walk::TypeOf())
//   shape   -              of its attribute shape (walk::ShapeOf())
//   device  -
//   file    nodes/y.pbtxt  as the path was given: relative or absolute; of
//                          --field only, not of the block of node show
//   comment y is x times w the lines of # at the top of its file, of many
//           lines; --field gives the first

#pragma once

#include <CLI/CLI.hpp>
#include <filesystem>
#include <map>
#include <memory>
#include <string>
#include <vector>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::nodes {

// The fields of a node, in the order of its block.
extern const std::vector<std::string> kFields;

// The fields of --field, as given: the command checks them.
using Selection = std::shared_ptr<std::vector<std::string>>;

// Adds -o, --field to `command`, whose lines are `lines`: "a line per node".
Selection AddField(CLI::App* command, const std::string& lines);

// The nodes of an area of a mount, the graph or the body of a function, and
// how their files are printed.
class Area {
public:
    // `def` is the area, as of walk::Area(); `relative` prints paths relative to
    // the current directory, as client::Display().
    Area(tensorflow::GraphDef def, std::filesystem::path root, std::string function, bool relative);

    const tensorflow::GraphDef& Def() const { return def_; }

    bool Has(const std::string& name) const { return nodes_.contains(name); }

    const tensorflow::NodeDef& Node(const std::string& name) const { return *nodes_.at(name); }

    // The file of the node `name`: nodes/y.pbtxt.
    std::string File(const std::string& name) const;

    // The directory of the scope `scope`, "" for the area, with a / at its end:
    // nodes/layer/.
    std::string Directory(const std::string& scope) const;

    // The value of `field` of the node `name`, "-" for none. A comment may
    // have many lines.
    std::string Value(const std::string& name, const std::string& field) const;

    // The values of `fields` of the node `name`, apart by a tab, as --field prints
    // them: a line, with the first line of a comment.
    std::string Values(const std::string& name, const std::vector<std::string>& fields) const;

    // The op, type and shape of the node `name`, those it has, apart by a space:
    // "Placeholder float [? 3]".
    std::string Summary(const std::string& name) const;

private:
    tensorflow::GraphDef def_;
    std::filesystem::path root_;
    std::string function_;
    bool relative_;
    std::map<std::string, const tensorflow::NodeDef*> nodes_;
};

} // namespace empiric::nodes
