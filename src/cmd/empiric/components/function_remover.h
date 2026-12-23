// Functions removed with their bodies, as empiric fn rm does: the nodes of a
// body in an order where each goes after those that take it. A function that a
// node calls stays, unless recursive.

#pragma once

#include <filesystem>
#include <string>

#include "cmd/empiric/components/function_reader.h"
#include "cmd/empiric/components/function_writer.h"
#include "cmd/empiric/components/node_order_builder.h"
#include "cmd/empiric/components/node_remover.h"

namespace empiric {

class FunctionRemover {
public:
    struct Settings {
        bool recursive = false; // what calls it too
        bool dry_run = false; // print the files, remove nothing
    };

    // The dependencies must outlive the remover.
    FunctionRemover(
        const FunctionReader& reader,
        const FunctionWriter& writer,
        const NodeOrderBuilder& builder,
        const NodeRemover& nodes
    )
        : reader_(reader)
        , writer_(writer)
        , builder_(builder)
        , nodes_(nodes) {}

    // Removes the function `name`, its name in the mount of the current
    // directory or its path, library/<f>. Throws std::runtime_error when it is
    // not there or cannot go.
    void Remove(const std::string& name, const Settings& settings) const;

private:
    // Removes the function `function` of the mount at `root`, named `given`:
    // what calls it first, area by area, as node rm -r; then its outputs, so
    // its ret names no node; then its body, leaves first; then its directory.
    void Remove(
        const std::filesystem::path& root,
        const std::string& given,
        const std::string& function,
        bool relative,
        const Settings& settings
    ) const;

    const FunctionReader& reader_;
    const FunctionWriter& writer_;
    const NodeOrderBuilder& builder_;
    const NodeRemover& nodes_;
};

} // namespace empiric
