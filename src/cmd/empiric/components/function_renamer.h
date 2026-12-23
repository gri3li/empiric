// A function renamed, as empiric fn mv does: its directory, as mv does, and
// what calls it follows: the op of a node, a function in an attribute, a
// gradient.

#pragma once

#include <string>

#include "cmd/empiric/components/function_editor.h"
#include "cmd/empiric/components/function_reader.h"

namespace empiric {

class FunctionRenamer {
public:
    // The dependencies must outlive the renamer.
    FunctionRenamer(const FunctionReader& reader, const FunctionEditor& editor)
        : reader_(reader)
        , editor_(editor) {}

    // Renames the function `name`, its name in the mount of the current
    // directory or its path, library/<f>, to `to`. Throws std::runtime_error
    // when it is not there, `to` is taken by a function or by an op of
    // TensorFlow, or the graph with the change is refused.
    void Rename(const std::string& name, const std::string& to) const;

private:
    const FunctionReader& reader_;
    const FunctionEditor& editor_;
};

} // namespace empiric
