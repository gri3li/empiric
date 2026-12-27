#include "inner/definition/node_editor.h"

#include "cmd/empiricd/inner/graph/node_editor.h"

namespace empiric::cmd::empiricd::inner::graph {

    void NodeEditor::Put(const tensorflow::NodeDef& node, const std::string& function) const {
        committer_.CommitNode(
            [&](tensorflow::GraphDef& def) {
                node_editor_.Put(def, node, function);
                keeps_.Remove(def, node.name(), function);
            },
            node.name(),
            function
        );
    }

    void NodeEditor::Remove(const std::string& name, const std::string& function) const {
        committer_.Commit([&](tensorflow::GraphDef& def) {
            node_editor_.Remove(def, name, function);
        });
    }

    void NodeEditor::Rename(
        const std::string& from,
        const std::string& to,
        const std::string& function
    ) const {
        committer_.Commit([&](tensorflow::GraphDef& def) {
            node_editor_.Rename(def, from, to, function);
            keeps_.Remove(def, to, function);
        });
    }

    void NodeEditor::Touch(
        const std::string& name,
        int64_t modify,
        const std::string& function
    ) const {
        committer_.Touch(name, function, modify);
    }

}
