// The changes of nodes. A change is in an area: the graph, or with `function`
// the body of that function, as in inner::definition::NodeEditor.

#pragma once

#include <cstdint>
#include <string>

#include "cmd/empiricd/inner/graph/committer.h"
#include "cmd/empiricd/inner/graph/keep_remover.h"
#include "inner/definition/node_editor.h"

namespace empiric::cmd::empiricd::inner::graph {

    class NodeEditor {
      public:
        // What it takes must outlive it.
        NodeEditor(
            Committer& committer,
            const KeepRemover& keeps,
            const ::empiric::inner::definition::NodeEditor& node_editor
        )
            : committer_(committer)
            , keeps_(keeps)
            , node_editor_(node_editor) {}

        // Adds a node, or replaces the node of its name: EINVAL for one that is
        // wrong in itself, while its inputs may be of no node. It removes the NoOps
        // .keep of the scopes above it, unless it is a .keep: it keeps them.
        void Put(const tensorflow::NodeDef& node, const std::string& function = "") const;
        // What takes the node stays as it is.
        void Remove(const std::string& name, const std::string& function = "") const;
        // A rename removes the NoOps .keep of the scopes above `to`: the node
        // moved there keeps them.
        void Rename(
            const std::string& from,
            const std::string& to,
            const std::string& function = ""
        ) const;
        // Sets the _mtime of a node, as utimens does, in nanoseconds since the
        // epoch; its _ctime becomes now.
        void Touch(const std::string& name, int64_t modify, const std::string& function = "") const;

      private:
        Committer& committer_;
        const KeepRemover& keeps_;
        const ::empiric::inner::definition::NodeEditor& node_editor_;
    };

}
