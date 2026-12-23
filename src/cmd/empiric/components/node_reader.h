// The nodes named by their files in a mount, each with its area, read from
// graph.pbtxt: one version of it per mount, whatever the number of nodes.

#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "cmd/empiric/components/node_area.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric {

class NodeReader {
public:
    struct Node {
        NodeArea area;
        std::string name; // in its area
    };

    // The node of the file `file`, its paths printed as `file` is given,
    // relative or absolute. Throws std::runtime_error when there is none.
    Node Read(const std::string& file);

    // The nodes of `area` that the values of --input name, x, x:0 or x=3: a
    // node whose output has a value; x:1 counts as x. Throws
    // std::invalid_argument for one that is not there.
    std::set<std::string> Fed(const NodeArea& area, const std::vector<std::string>& inputs) const;

private:
    std::map<std::filesystem::path, tensorflow::GraphDef> graphs_; // by mount root
};

} // namespace empiric
