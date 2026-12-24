#include "inner/definition/function_editor.h"

#include <cerrno>

#include "cmd/empiricd/inner/graph/change_error.h"
#include "cmd/empiricd/inner/graph/function_editor.h"
#include "inner/op/registry.h"

namespace empiric::cmd::empiricd::inner::graph {

    void FunctionEditor::Make(const std::string& name) const {
        NotAnOp(name);
        committer_.Commit(
            [&](tensorflow::GraphDef& def) { function_editor_.Make(def, name); },
            name
        );
    }

    void FunctionEditor::Put(const tensorflow::FunctionDef& function) const {
        const std::string& name = function.signature().name();
        committer_.Commit(
            [&](tensorflow::GraphDef& def) { function_editor_.Put(def, function); },
            name
        );
    }

    void FunctionEditor::Remove(const std::string& name) const {
        committer_.Commit([&](tensorflow::GraphDef& def) { function_editor_.Remove(def, name); });
    }

    void FunctionEditor::Rename(const std::string& from, const std::string& to) const {
        NotAnOp(to);
        committer_.Commit(
            [&](tensorflow::GraphDef& def) { function_editor_.Rename(def, from, to); },
            to
        );
    }

    void FunctionEditor::NotAnOp(const std::string& name) const {
        if (registry_.Has(name)) {
            throw ChangeError(EEXIST, name + " is an op of TensorFlow");
        }
    }

}
