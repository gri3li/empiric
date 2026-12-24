// The text written to a file, put into the definition.

#pragma once

#include "cmd/empiricd/inner/files/change_runner.h"
#include "cmd/empiricd/inner/files/handle.h"
#include "cmd/empiricd/inner/graph/committer.h"
#include "cmd/empiricd/inner/graph/function_editor.h"
#include "cmd/empiricd/inner/graph/node_editor.h"
#include "inner/definition/text_parser.h"

namespace empiric::cmd::empiricd::inner::files {

    class Committer {
      public:
        // What it takes must outlive it.
        Committer(
            graph::Committer& graph,
            const graph::NodeEditor& nodes,
            const graph::FunctionEditor& functions,
            const ChangeRunner& runner,
            const ::empiric::inner::definition::TextParser& text_parser
        )
            : graph_(graph)
            , nodes_(nodes)
            , functions_(functions)
            , runner_(runner)
            , text_parser_(text_parser) {}

        // Commits the text of `handle` if it changed: the node named by the path,
        // the function for the file of a function, or the graph for graph.pbtxt. With `written_only`,
        // only if it was written to. Returns 0 or -errno.
        int Commit(Handle& handle, bool written_only = false) const;

      private:
        // The message of a written text; a text that is none is refused with
        // EINVAL.
        template <class Parse>
        static auto Parsed(const Parse& parse);

        graph::Committer& graph_;
        const graph::NodeEditor& nodes_;
        const graph::FunctionEditor& functions_;
        const ChangeRunner& runner_;
        const ::empiric::inner::definition::TextParser& text_parser_;
    };

}
