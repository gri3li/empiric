// The objects of the process, made in the order of their dependencies and
// ending in the reverse one. It only makes them and hands them out: a class is
// given what it depends on and knows nothing of the container, which only
// main() and the operations of FUSE see, the latter as private_data.

#pragma once

#include <filesystem>
#include <string>
#include <utility>

#include "cmd/empiricd/inner/daemon/graph_publisher.h"
#include "cmd/empiricd/inner/files/fuse_api.h"
#include "cmd/empiricd/inner/files/mount.h"
#include "cmd/empiricd/inner/graph/definition.h"
#include "tree/tree.h"

namespace empiric::cmd::empiricd {

class Container {
public:
    // Reads the graph in `graph`, as graph::Definition does, and throws as it.
    Container(const std::string& graph, tree::Info info)
        : publisher_(std::filesystem::path(info.logdir))
        , definition_(graph, [this](const tensorflow::GraphDef& def) { publisher_.Publish(def); })
        , mount_(definition_, std::move(info)) {}

    // The container of the request of FUSE that the thread serves.
    static Container& Current() {
        return *static_cast<Container*>(fuse_get_context()->private_data);
    }

    inner::daemon::GraphPublisher& publisher() { return publisher_; }

    inner::graph::Definition& definition() { return definition_; }

    inner::files::Mount& mount() { return mount_; }

private:
    inner::daemon::GraphPublisher publisher_;
    inner::graph::Definition definition_;
    inner::files::Mount mount_;
};

} // namespace empiric::cmd::empiricd
