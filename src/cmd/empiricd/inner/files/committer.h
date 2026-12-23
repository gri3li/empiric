// The text written to a file, put into the definition.

#pragma once

#include "cmd/empiricd/inner/files/change_runner.h"
#include "cmd/empiricd/inner/files/handle.h"
#include "cmd/empiricd/inner/graph/definition.h"

namespace empiric::cmd::empiricd::inner::files {

class Committer {
public:
    // `definition` and `runner` must outlive the committer.
    Committer(graph::Definition& definition, const ChangeRunner& runner)
        : definition_(definition)
        , runner_(runner) {}

    // Commits the text of `handle` if it changed: Put() of the node named by
    // the path, PutFunction() for the file of a function, or PutGraph() for
    // graph.pbtxt. With `written_only`, only if it was written to. Returns 0
    // or -errno.
    int Commit(Handle& handle, bool written_only = false) const;

private:
    // The message of a written text; a text that is none is refused with
    // EINVAL.
    template <class Parse>
    static auto Parsed(const Parse& parse);

    graph::Definition& definition_;
    const ChangeRunner& runner_;
};

} // namespace empiric::cmd::empiricd::inner::files
