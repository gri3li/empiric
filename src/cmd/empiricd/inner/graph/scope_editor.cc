#include "cmd/empiricd/inner/graph/scope_editor.h"

#include <cerrno>

#include "cmd/empiricd/inner/graph/change_error.h"
#include "inner/definition/node_editor.h"
#include "inner/layout/location.h"

namespace empiric::cmd::empiricd::inner::graph {

    void ScopeEditor::Rename(
        const std::string& from,
        const std::string& to,
        const std::string& function
    ) const {
        if (function.empty()) {
            KeepTemporary(from);
        }
        committer_.Commit(
            [&](tensorflow::GraphDef& def) {
                node_editor_.RenameScope(def, from, to, function);
                keeps_.Remove(def, to, function);
            },
            function
        );
    }

    void ScopeEditor::Make(const std::string& scope, const std::string& function) const {
        if (function.empty() && scope == ::empiric::inner::layout::Location::kTemporary) {
            throw ChangeError(EEXIST, "the scope " + scope + " exists: it is always there");
        }
        store_.Read([&](const Graph& graph) {
            const NodeIndex* nodes = &graph.nodes;
            if (!function.empty()) {
                const auto it = graph.functions.find(function);
                if (it == graph.functions.end()) {
                    throw ChangeError(ENOENT, "no function " + function);
                }
                nodes = &it->second.nodes;
            }
            if (Graph::IsScope(*nodes, scope)) {
                throw ChangeError(EEXIST, "the scope " + scope + " exists");
            }
        });
        // Another change may come between the two: Put() checks the name again.
        tensorflow::NodeDef keep;
        keep.set_name(scope + "/" + ::empiric::inner::layout::Location::kKeep);
        keep.set_op("NoOp");
        nodes_.Put(keep, function);
    }

    void ScopeEditor::Remove(const std::string& scope, const std::string& function) const {
        if (function.empty()) {
            KeepTemporary(scope);
        }
        const std::string keep = scope + "/" + ::empiric::inner::layout::Location::kKeep;
        committer_.Commit(
            [&](tensorflow::GraphDef& def) {
                const std::string prefix = scope + "/";
                bool found = false;
                for (const tensorflow::NodeDef& node : NodesOf(def, function)) {
                    if (node.name().starts_with(prefix)) {
                        found = true;
                        if (node.name() != keep) {
                            throw ChangeError(
                                ENOTEMPTY,
                                "the scope " + scope + " has " + node.name()
                            );
                        }
                    }
                }
                if (!found) {
                    throw ChangeError(ENOENT, "no scope " + scope);
                }
                node_editor_.Remove(def, keep, function);
            },
            function
        );
    }

    void ScopeEditor::KeepTemporary(const std::string& scope) {
        if (scope == ::empiric::inner::layout::Location::kTemporary) {
            throw ChangeError(
                EBUSY,
                std::string(::empiric::inner::layout::Location::kTemporary) +
                    " is the scope of the temporary nodes, always there"
            );
        }
    }

    const google::protobuf::RepeatedPtrField<tensorflow::NodeDef>& ScopeEditor::NodesOf(
        const tensorflow::GraphDef& def,
        const std::string& function
    ) {
        if (function.empty()) {
            return def.node();
        }
        for (const tensorflow::FunctionDef& f : def.library().function()) {
            if (f.signature().name() == function) {
                return f.node_def();
            }
        }
        throw ChangeError(ENOENT, "no function " + function);
    }

}
