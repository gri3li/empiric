// The nodes named by their files in a mount, each with its area, read from
// graph.pbtxt: one version of it per mount, whatever the number of nodes.

#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "client/client.h"
#include "cmd/empiric/handlers/node/inner/area.h"
#include "cmd/empiric/handlers/node/inner/area_extractor.h"
#include "cmd/empiric/handlers/node/inner/output_formatter.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::node {

class Reader {
public:
    // `areas` and `outputs` must outlive the reader.
    Reader(const AreaExtractor& areas, const OutputFormatter& outputs)
        : areas_(areas)
        , outputs_(outputs) {}

    struct Node {
        Area area;
        std::string name; // in its area
    };

    // The node of the file `file`, its paths printed as `file` is given,
    // relative or absolute. Throws std::runtime_error when there is none.
    Node Read(const std::string& file);

    // The node file `file`, there or not, of nodes/ or of the body of a
    // function of `graph`. Throws std::runtime_error for a file that is not
    // one, or of a function the graph has not.
    client::NodeFile Locate(const std::string& file, const tensorflow::GraphDef& graph) const;

    // The nodes of `area` that the values of --input name, x, x:0 or x=3: a
    // node whose output has a value; x:1 counts as x. Throws
    // std::invalid_argument for one that is not there.
    std::set<std::string> Fed(const Area& area, const std::vector<std::string>& inputs) const;

private:
    std::map<std::filesystem::path, tensorflow::GraphDef> graphs_; // by mount root
    const AreaExtractor& areas_;
    const OutputFormatter& outputs_;
};

} // namespace empiric::cmd::empiric::handlers::node
