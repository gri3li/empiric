// What the tree shows of the definition, from the graph as it is now.

#pragma once

#include <optional>
#include <string>

#include "cmd/empiricd/inner/graph/definition.h"
#include "tree/tree.h"

namespace empiric::cmd::empiricd::inner::files {

class TreeReader {
public:
    // `definition` and `info`, the files of .empiric/, must outlive the reader.
    TreeReader(const graph::Definition& definition, const tree::Info& info)
        : definition_(definition)
        , info_(info) {}

    // The entry of the tree at `path`.
    std::optional<tree::Entry> Find(const char* path, bool list = false) const;

    // The node that declares the resource `name` of resources/; none if the
    // definition declares no such resource. A copy: the server is asked
    // without the lock.
    std::optional<tensorflow::NodeDef> Declaration(const std::string& name) const;

private:
    const graph::Definition& definition_;
    const tree::Info& info_;
};

} // namespace empiric::cmd::empiricd::inner::files
