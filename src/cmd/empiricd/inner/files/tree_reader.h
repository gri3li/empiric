// What the tree shows: the definition, from the graph as it is now, and the
// drafts beside its nodes.

#pragma once

#include <optional>
#include <string>

#include "cmd/empiricd/inner/files/draft_store.h"
#include "cmd/empiricd/inner/files/entry.h"
#include "cmd/empiricd/inner/files/tree_builder.h"
#include "cmd/empiricd/inner/graph/store.h"

namespace empiric::cmd::empiricd::inner::files {

    class TreeReader {
      public:
        // What it takes must outlive the reader.
        TreeReader(const graph::Store& store, const TreeBuilder& builder, const DraftStore& drafts)
            : store_(store)
            , builder_(builder)
            , drafts_(drafts) {}

        // The entry of the tree at `path`.
        std::optional<Entry> Find(const char* path, bool list = false) const;

        // The node that declares the resource `name` of resources/; none if the
        // definition declares no such resource. A copy: the server is asked
        // without the lock.
        std::optional<tensorflow::NodeDef> Declaration(const std::string& name) const;

      private:
        const graph::Store& store_;
        const TreeBuilder& builder_;
        const DraftStore& drafts_;
    };

}
