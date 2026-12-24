// Every change of the definition: it keeps the GraphDef, a copy of it that
// TensorFlow checked and the file of the graph alike.

#pragma once

#include <cstdint>
#include <functional>
#include <memory>
#include <mutex>
#include <string>

#include "cmd/empiricd/inner/graph/keep_remover.h"
#include "cmd/empiricd/inner/graph/saver.h"
#include "cmd/empiricd/inner/graph/stamper.h"
#include "cmd/empiricd/inner/graph/store.h"
#include "inner/definition/checked.h"
#include "inner/definition/edit_error.h"
#include "inner/definition/function_checker.h"
#include "inner/definition/node_editor.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/validator.h"

namespace empiric::cmd::empiricd::inner::graph {

    class Committer {
      public:
        // Called with the graph after each save, in the order of the saves, such
        // as to write it for TensorBoard; without its temporary nodes, as saved.
        // It must not throw: the change is made.
        using Saved = std::function<void(const tensorflow::GraphDef&)>;
        using Edit = std::function<void(tensorflow::GraphDef&)>;

        // Has TensorFlow check the graph of `store`; every change is saved to
        // `path`. `store`, `keeps` and `text_formatter`,
        // `node_editor`, `validator`, `function_checker`, `saver` and `stamper` must
        // outlive the committer.
        Committer(
            Store& store,
            const KeepRemover& keeps,
            std::string path,
            const ::empiric::inner::definition::TextFormatter& text_formatter,
            const ::empiric::inner::definition::NodeEditor& node_editor,
            const ::empiric::inner::definition::Validator& validator,
            const ::empiric::inner::definition::FunctionChecker& function_checker,
            const Saver& saver,
            const Stamper& stamper,
            Saved saved = {}
        );

        // "", or why TensorFlow refused the graph: then the definition is read-only.
        const std::string& ReadOnly() const { return read_only_; }

        // The changes throw ChangeError.
        //
        // Applies `edit` to a copy of the GraphDef, has TensorFlow check the result
        // in a new checked graph, and the function `function` if any by a call of
        // its own, saves it, then puts both in place.
        void Commit(const Edit& edit, const std::string& function = "");
        // Adds a node of the graph, or replaces the node of its name; see
        // NodeEditor::Put().
        void PutNode(const tensorflow::NodeDef& node);
        // Replaces the whole graph, functions included.
        void PutGraph(const tensorflow::GraphDef& def);
        // Commits an `edit` of what TensorFlow does not check, such as the times.
        void CommitUnchecked(const Edit& edit);

      private:
        // Sets the times of the nodes of `def` (inner::definition::Times), saves it,
        // then puts it and `next` in place. No `next`: checked_ took the change
        // itself, by Extend().
        void Finish(
            tensorflow::GraphDef& def,
            std::unique_ptr<::empiric::inner::definition::Checked> next
        );
        void RequireChecked() const;
        // Runs a structural edit; its refusal becomes a ChangeError.
        static void Structural(const std::function<void()>& edit);
        static int Code(::empiric::inner::definition::Fault fault);
        // The persistent part of a graph as it is saved: two alike save the same.
        std::string SavedText(const tensorflow::GraphDef& def) const;

        Store& store_;
        const KeepRemover& keeps_;
        const std::string path_;
        const ::empiric::inner::definition::TextFormatter& text_formatter_;
        const ::empiric::inner::definition::NodeEditor& node_editor_;
        const ::empiric::inner::definition::Validator& validator_;
        const ::empiric::inner::definition::FunctionChecker& function_checker_;
        const Saver& saver_;
        const Stamper& stamper_;
        const Saved saved_;
        std::string read_only_; // why there is no checked graph

        // Taken for a whole change, so changes come one by one; readers of the
        // store do not wait for it.
        std::mutex writer_;
        // The graph as TensorFlow checked it; none for a read-only definition. Only
        // used under writer_.
        std::unique_ptr<::empiric::inner::definition::Checked> checked_;
    };

}
