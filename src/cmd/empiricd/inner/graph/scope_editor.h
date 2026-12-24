// The changes of scopes, in the area of `function` as for NodeEditor.

#pragma once

#include <string>

#include "cmd/empiricd/inner/graph/committer.h"
#include "cmd/empiricd/inner/graph/keep_remover.h"
#include "cmd/empiricd/inner/graph/node_editor.h"
#include "cmd/empiricd/inner/graph/store.h"
#include "inner/definition/node_editor.h"

namespace empiric::cmd::empiricd::inner::graph {

    class ScopeEditor {
      public:
        // What it takes must outlive it.
        ScopeEditor(
            const Store& store,
            Committer& committer,
            const NodeEditor& nodes,
            const KeepRemover& keeps,
            const ::empiric::inner::definition::NodeEditor& node_editor
        )
            : store_(store)
            , committer_(committer)
            , nodes_(nodes)
            , keeps_(keeps)
            , node_editor_(node_editor) {}

        void Rename(
            const std::string& from,
            const std::string& to,
            const std::string& function = ""
        ) const;
        // Makes a scope with a NoOp "<scope>/.keep", as mkdir does. EEXIST when
        // the scope has nodes.
        void Make(const std::string& scope, const std::string& function = "") const;
        // Removes a scope whose only node is its "<scope>/.keep", as rmdir does.
        // ENOTEMPTY when it has other nodes.
        void Remove(const std::string& scope, const std::string& function = "") const;

      private:
        // Refuses a change that would remove or move nodes/tmp/: the tree shows it
        // always, with no node in the graph to keep it.
        static void KeepTemporary(const std::string& scope);
        // The nodes of an area: of the graph, or of the body of `function`; ENOENT
        // for no such function.
        static const google::protobuf::RepeatedPtrField<tensorflow::NodeDef>& NodesOf(
            const tensorflow::GraphDef& def,
            const std::string& function
        );

        const Store& store_;
        Committer& committer_;
        const NodeEditor& nodes_;
        const KeepRemover& keeps_;
        const ::empiric::inner::definition::NodeEditor& node_editor_;
    };

}
