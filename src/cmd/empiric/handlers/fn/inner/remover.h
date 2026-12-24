// Functions removed with their bodies, as empiric fn rm does: the nodes of a
// body in an order where each goes after those that take it. A function that a
// node calls stays, unless recursive.

#pragma once

#include <filesystem>
#include <string>

#include "cmd/empiric/handlers/fn/inner/reader.h"
#include "cmd/empiric/handlers/fn/inner/writer.h"
#include "cmd/empiric/inner/client/locator.h"
#include "cmd/empiric/inner/client/node_file.h"
#include "cmd/empiric/inner/client/path_formatter.h"
#include "cmd/empiric/inner/client/reader.h"
#include "cmd/empiric/inner/node/removal_order_builder.h"
#include "cmd/empiric/inner/node/remover.h"
#include "inner/definition/function_editor.h"

namespace empiric::cmd::empiric::handlers::fn {

    class Remover {
      public:
        struct Settings {
            bool recursive = false; // what calls it too
            bool dry_run = false; // print the files, remove nothing
        };

        // What it takes must outlive it.
        Remover(
            const Reader& reader,
            const Writer& writer,
            const inner::node::RemovalOrderBuilder& builder,
            const inner::node::Remover& nodes,
            const inner::client::Locator& locator,
            const inner::client::Reader& mount_reader,
            const inner::client::PathFormatter& paths,
            const ::empiric::inner::definition::FunctionEditor& function_editor
        )
            : reader_(reader)
            , writer_(writer)
            , builder_(builder)
            , nodes_(nodes)
            , locator_(locator)
            , mount_reader_(mount_reader)
            , paths_(paths)
            , function_editor_(function_editor) {}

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
        const inner::node::RemovalOrderBuilder& builder_;
        const inner::node::Remover& nodes_;
        const inner::client::Locator& locator_;
        const inner::client::Reader& mount_reader_;
        const inner::client::PathFormatter& paths_;
        const ::empiric::inner::definition::FunctionEditor& function_editor_;
    };

}
