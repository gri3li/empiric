// The changes of the functions of the library, as mkdir, the write of the file
// of a function, rmdir and mv of its directory do. TensorFlow checks a body
// only where a node calls it, so a changed function is checked by a call of its
// own (CheckFunction()).

#pragma once

#include <string>

#include "cmd/empiricd/inner/graph/committer.h"
#include "inner/definition/function_editor.h"

namespace empiric::cmd::empiricd::inner::graph {

class FunctionEditor {
public:
    // What it takes must outlive it.
    FunctionEditor(
        Committer& committer,
        const ::empiric::inner::definition::FunctionEditor& function_editor
    )
        : committer_(committer)
        , function_editor_(function_editor) {}

    void Make(const std::string& name) const;
    void Put(const tensorflow::FunctionDef& function) const;
    // ENOTEMPTY for the removal of a function with a body, EBUSY of one that
    // is called.
    void Remove(const std::string& name) const;
    void Rename(const std::string& from, const std::string& to) const;

private:
    // A function cannot take the name of an op: TensorFlow would refuse the
    // graph, and the name is taken, as by a function.
    static void NotAnOp(const std::string& name);

    Committer& committer_;
    const ::empiric::inner::definition::FunctionEditor& function_editor_;
};

} // namespace empiric::cmd::empiricd::inner::graph
