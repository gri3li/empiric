// Node files removed, as empiric node rm does: all checked first against one
// version of graph.pbtxt, then one unlink each, those that refer to others
// first. Nothing is removed when one of the nodes cannot go. The nodes are of
// one area: nodes/, or the body of one function.

#pragma once

#include <filesystem>
#include <string>
#include <vector>

#include "cmd/empiric/inner/node/removal_order_builder.h"

namespace empiric::cmd::empiric::inner::node {

class Remover {
public:
    struct Settings {
        bool recursive = false; // those that refer to them too
        bool dry_run = false; // print the files, remove nothing
    };

    // `builder` must outlive the remover.
    explicit Remover(const RemovalOrderBuilder& builder)
        : builder_(builder) {}

    // Removes the node files `files`. Throws std::runtime_error when they are
    // not of one area of one mount, or as below.
    void Remove(const std::vector<std::string>& files, const Settings& settings) const;

    // Removes the nodes `names` of the area of `function`, "" for nodes/, of
    // the mount at `root`. `files` are their files as the user named them, for
    // the errors; `relative` prints paths relative to the current directory.
    // Throws std::runtime_error for a node that is not there or cannot go.
    void Remove(
        const std::filesystem::path& root,
        const std::string& function,
        const std::vector<std::string>& names,
        const std::vector<std::string>& files,
        bool relative,
        const Settings& settings
    ) const;

private:
    const RemovalOrderBuilder& builder_;
};

} // namespace empiric::cmd::empiric::inner::node
