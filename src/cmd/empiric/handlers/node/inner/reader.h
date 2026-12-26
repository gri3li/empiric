// The nodes named by their files in a mount, each with its area, read from
// .empiric/graph.pb: one version of it per mount, whatever the number of nodes.

#pragma once

#include <filesystem>
#include <map>
#include <set>
#include <string>
#include <vector>

#include "cmd/empiric/handlers/node/inner/area.h"
#include "cmd/empiric/handlers/node/inner/area_extractor.h"
#include "cmd/empiric/handlers/node/inner/output_formatter.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/node_file.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class Reader {
      public:
        // What it takes must outlive it.
        Reader(
            const AreaExtractor& areas,
            const OutputFormatter& outputs,
            const inner::client::Locator& locator,
            const inner::client::Reader& mount_reader,
            const inner::client::PathFormatter& paths
        )
            : areas_(areas)
            , outputs_(outputs)
            , locator_(locator)
            , mount_reader_(mount_reader)
            , paths_(paths) {}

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
        inner::client::NodeFile Locate(
            const std::string& file,
            const tensorflow::GraphDef& graph
        ) const;

        // The nodes of `area` that the values of --input name, x, x:0 or x=3: a
        // node whose output has a value; x:1 counts as x. Throws
        // std::invalid_argument for one that is not there.
        std::set<std::string> Fed(const Area& area, const std::vector<std::string>& inputs) const;

      private:
        std::map<std::filesystem::path, tensorflow::GraphDef> graphs_; // by mount root
        const AreaExtractor& areas_;
        const OutputFormatter& outputs_;
        const inner::client::Locator& locator_;
        const inner::client::Reader& mount_reader_;
        const inner::client::PathFormatter& paths_;
    };

}
