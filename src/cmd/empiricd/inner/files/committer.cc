#include "cmd/empiricd/inner/files/committer.h"

#include <cerrno>
#include <mutex>
#include <stdexcept>

#include "cmd/empiricd/inner/graph/change_error.h"
#include "inner/definition/text_parser.h"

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
            if (handle.location.kind == ::empiric::inner::layout::Kind::kGraph) {
                graph_.PutGraph(Parsed([&] { return text_parser_.Graph(handle.text); }));

                return;
            }
            // The path is the name: a name in the text, if any, is not.
            if (handle.location.kind == ::empiric::inner::layout::Kind::kFunction) {
                tensorflow::FunctionDef function = Parsed([&] {
                    return text_parser_.Function(handle.text);
                });
                function.mutable_signature()->set_name(handle.location.function);
                functions_.Put(function);

                return;
            }
            tensorflow::NodeDef node = Parsed([&] { return text_parser_.Node(handle.text); });
            node.set_name(handle.location.name);
            nodes_.Put(node, handle.location.function);
        });
    }

}
