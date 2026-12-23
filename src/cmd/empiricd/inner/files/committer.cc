#include "cmd/empiricd/inner/files/committer.h"

#include <cerrno>
#include <mutex>
#include <stdexcept>

#include "definition/text.h"

namespace empiric::cmd::empiricd::inner::files {

template <class Parse>
auto Committer::Parsed(const Parse& parse) {
    try {
        return parse();
    } catch (const std::invalid_argument& error) {
        throw graph::ChangeError(EINVAL, error.what());
    }
}

int Committer::Commit(Handle& handle, bool written_only) const {
    const std::lock_guard lock(handle.mutex);
    if (!handle.dirty || (written_only && !handle.written)) {
        return 0;
    }
    // Committed or refused, the text is done with: close() gives the answer.
    handle.dirty = false;
    handle.written = false;
    return runner_.Run("write", handle.path, [&] {
        if (handle.location.kind == layout::Kind::kGraph) {
            definition_.PutGraph(Parsed([&] { return definition::ParseGraph(handle.text); }));
            return;
        }
        // The path is the name: a name in the text, if any, is not.
        if (handle.location.kind == layout::Kind::kFunction) {
            tensorflow::FunctionDef function =
                Parsed([&] { return definition::ParseFunction(handle.text); });
            function.mutable_signature()->set_name(handle.location.function);
            definition_.PutFunction(function);
            return;
        }
        tensorflow::NodeDef node = Parsed([&] { return definition::ParseNode(handle.text); });
        node.set_name(handle.location.name);
        definition_.Put(node, handle.location.function);
    });
}

} // namespace empiric::cmd::empiricd::inner::files
