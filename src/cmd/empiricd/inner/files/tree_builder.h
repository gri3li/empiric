// The tree of a mount, made on demand from a graph: nothing of it is kept
// between requests. The meaning of paths is in inner/layout/location.h, and all text
// comes from inner::definition::TextFormatter.
//
// A node of nodes/ starts with the shebang of layout and a blank line, and is
// executable (0755), so ./y.pbtxt runs it; a node of a function is not run
// alone. What can be changed is writable: the nodes of the graph and of the
// bodies, their scopes, library/, a function and its function.pbtxt.
// The root is not. resources/ has a read-only file for each
// resource the graph declares, by scope, empty here: its value is read on open.
// A scope wins over a resource of its name.

#pragma once

#include <initializer_list>
#include <optional>
#include <string>
#include <vector>

#include "cmd/empiricd/inner/files/entry.h"
#include "cmd/empiricd/inner/files/info.h"
#include "cmd/empiricd/inner/files/op_store.h"
#include "cmd/empiricd/inner/graph/graph.h"
#include "inner/definition/binary_formatter.h"
#include "inner/definition/text_formatter.h"
#include "inner/layout/location.h"

namespace empiric::cmd::empiricd::inner::files {

    class TreeBuilder {
      public:
        // What it takes must outlive it.
        TreeBuilder(
            const Info& info,
            const OpStore& ops,
            const ::empiric::inner::definition::TextFormatter& text_formatter,
            const ::empiric::inner::definition::BinaryFormatter& binary_formatter
        )
            : info_(info)
            , ops_(ops)
            , text_formatter_(text_formatter)
            , binary_formatter_(binary_formatter) {}

        // The entry at `path`, such as "/nodes/y.pbtxt"; none if there is no such
        // path. `list` asks for the names in a directory. The caller keeps `graph`
        // from changing meanwhile.
        std::optional<Entry> Build(
            const graph::Graph& graph,
            const std::string& path,
            bool list
        ) const;

      private:
        static Entry Dir(bool writable, std::vector<std::string> names = {});

        static Entry File(bool writable, std::string text);

        // A node of nodes/: writable, and run by its first line, the shebang, which
        // a blank line parts from the rest.
        Entry Runnable(const tensorflow::NodeDef& node) const;

        // What is right in the scope: "mul.pbtxt" for a node, "layer" for a scope.
        // A node and a scope may have one name: "dense.pbtxt" and "dense".
        static std::vector<std::string> ScopeNames(
            const graph::NodeIndex& nodes,
            const std::string& scope
        );

        // An entry of resources/: a scope of resources, or a resource.
        static std::optional<Entry> Resource(
            const graph::Graph& graph,
            const std::string& name,
            bool list
        );

        // The path of the library of custom ops `name`; none for TensorFlow itself.
        std::optional<std::string> LibraryPath(const std::string& name) const;

        // The entry of `location`, without its times; a node gets its own.
        std::optional<Entry> Untimed(
            const graph::Graph& graph,
            const ::empiric::inner::layout::Location& location,
            bool list
        ) const;

        const Info& info_;
        const OpStore& ops_;
        const ::empiric::inner::definition::TextFormatter& text_formatter_;
        const ::empiric::inner::definition::BinaryFormatter& binary_formatter_;
    };

}
