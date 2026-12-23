// The changes of the functions of the library, as mkdir, the write of the file
// of a function, rmdir and mv of its directory do. TensorFlow checks a body
// only where a node calls it, so a changed function is checked by a call of its
// own (CheckFunction()).

#pragma once

#include <string>

#include "cmd/empiricd/inner/graph/committer.h"

namespace empiric::cmd::empiricd::inner::graph {

class FunctionEditor {
public:
    // `committer` must outlive the editor.
    explicit FunctionEditor(Committer& committer)
        : committer_(committer) {}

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
};

} // namespace empiric::cmd::empiricd::inner::graph
