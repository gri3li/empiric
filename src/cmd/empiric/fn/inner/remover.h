// Functions removed with their bodies, as empiric fn rm does: the nodes of a
// body in an order where each goes after those that take it. A function that a
// node calls stays, unless recursive.

#pragma once

#include <filesystem>
#include <string>

#include "cmd/empiric/fn/inner/reader.h"
#include "cmd/empiric/fn/inner/writer.h"
#include "inner/node/removal_order_builder.h"
#include "inner/node/remover.h"

namespace empiric::cmd::empiric::fn {

class Remover {
public:
    struct Settings {
        bool recursive = false; // what calls it too
        bool dry_run = false; // print the files, remove nothing
    };

    // The dependencies must outlive the remover.
    Remover(
        const Reader& reader,
        const Writer& writer,
        const ::empiric::node::RemovalOrderBuilder& builder,
        const ::empiric::node::Remover& nodes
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
    // Fails with the errno of a step that the check let through.
    [[noreturn]] static void Changed(const std::string& what);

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

    const Reader& reader_;
    const Writer& writer_;
    const ::empiric::node::RemovalOrderBuilder& builder_;
    const ::empiric::node::Remover& nodes_;
};

} // namespace empiric::cmd::empiric::fn
