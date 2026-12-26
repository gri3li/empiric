// Every change of the definition: it keeps the GraphDef and the file of the
// graph alike. The file is the truth: every change is saved to it at once, so
// when another program changes it, such as git, it is read anew and nothing is
// lost. What a node names may not be there, or not fit: whether
// TensorFlow accepts the graph is found out by a run, and by empiric check. So
// nodes that depend on each other are changed one by one.

#pragma once

#include <chrono>
#include <functional>
#include <mutex>
#include <optional>
#include <string>

#include "cmd/empiricd/inner/graph/file_stamp.h"
#include "cmd/empiricd/inner/graph/loader.h"
#include "cmd/empiricd/inner/graph/saver.h"
#include "cmd/empiricd/inner/graph/stamper.h"
#include "cmd/empiricd/inner/graph/store.h"
#include "inner/definition/completer.h"
#include "inner/definition/edit_error.h"
#include "inner/definition/node_checker.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/validator.h"
#include "inner/log/logger.h"

namespace empiric::cmd::empiricd::inner::graph {

    class Committer {
      public:
        // Called with the graph after each save, in the order of the saves, such
        // as to write it for TensorBoard. It must not throw: the change is made.
        using Saved = std::function<void(const tensorflow::GraphDef&)>;
        using Edit = std::function<void(tensorflow::GraphDef&)>;

        // Every change of the graph of `store` is saved to `path`. What it takes
        // must outlive the committer.
        Committer(
            Store& store,
            std::string path,
            const Loader& loader,
            const ::empiric::inner::definition::TextFormatter& text_formatter,
            const ::empiric::inner::definition::Validator& validator,
            const ::empiric::inner::definition::Completer& completer,
            const ::empiric::inner::definition::NodeChecker& node_checker,
            const Saver& saver,
            const Stamper& stamper,
            const ::empiric::inner::log::Logger& logger,
            Saved saved = {}
        );

        // Reads the file of the graph anew if another program has changed it. One
        // that is not a graph, or is still being written, leaves the graph as it is.
        // A file that is gone does too: the next change makes it.
        void Refresh();

        // The changes throw ChangeError: EIO too while the file is not a graph, as a
        // save would lose what is in it.
        //
        // Applies `edit` to a copy of the GraphDef, fills in the attributes that
        // the inputs of its nodes tell, those of nodes written before their inputs
        // too, saves it, then puts it in place.
        void Commit(const Edit& edit);
        // Adds a node of the graph, or of the body of `function`, by `edit`. The
        // node, which has the name `name` after it, gets the defaults of its
        // attributes, and has to be right by itself.
        void CommitNode(const Edit& edit, const std::string& name, const std::string& function);
        // Replaces the whole graph, functions included. The nodes that it changes
        // have to be right by themselves.
        void PutGraph(const tensorflow::GraphDef& def);
        // Commits an `edit` that changes no inputs or attributes that they tell,
        // such as of the times.
        void CommitAsIs(const Edit& edit);

      private:
        // How long to wait for a program that writes the file to be done, in steps.
        static constexpr std::chrono::milliseconds kSettleStep{50};
        static constexpr int kSettleSteps = 10;
        // How often to do an edit again when the file changes under it.
        static constexpr int kTries = 10;

        // Applies `edit` to the graph of the file, then sets the times of the nodes
        // (inner::definition::Times), saves the graph and puts it in place. Under
        // writer_.
        void Finish(const Edit& edit);
        // Refresh() under writer_. Throws std::runtime_error with why the file cannot
        // be read.
        void Reload();
        // The version of the file once it does not change for a step. Throws
        // std::runtime_error if it goes on changing.
        std::optional<FileStamp> Settled() const;
        // Whether the version `stamp` is the one in the store.
        bool Known(const std::optional<FileStamp>& stamp) const;
        void Know(const std::optional<FileStamp>& stamp);
        // Throws ChangeError with what is wrong with `node` by itself.
        void Check(
            const tensorflow::NodeDef& node,
            const tensorflow::OpRegistryInterface& ops,
            bool body
        ) const;
        // Checks the nodes of `nodes` that are not the same in `before`.
        void CheckChanged(
            const google::protobuf::RepeatedPtrField<tensorflow::NodeDef>& nodes,
            const google::protobuf::RepeatedPtrField<tensorflow::NodeDef>& before,
            const tensorflow::OpRegistryInterface& ops,
            bool body
        ) const;
        static int Code(::empiric::inner::definition::Fault fault);
        // The graph as it is saved: two alike save the same.
        std::string SavedText(const tensorflow::GraphDef& def) const;

        Store& store_;
        const std::string path_;
        const ::empiric::inner::definition::TextFormatter& text_formatter_;
        const ::empiric::inner::definition::Validator& validator_;
        const ::empiric::inner::definition::Completer& completer_;
        const ::empiric::inner::definition::NodeChecker& node_checker_;
        const Loader& loader_;
        const Saver& saver_;
        const Stamper& stamper_;
        const ::empiric::inner::log::Logger& logger_;
        const Saved saved_;

        // Taken for a whole change, so changes come one by one; readers of the
        // store do not wait for it.
        std::mutex writer_;

        mutable std::mutex stamp_mutex_; // of the two below, set under writer_
        std::optional<FileStamp> stamp_; // of the file in the store; none for no file
        // Of a file that could not be read, not to read it again until it changes,
        // and why.
        std::optional<FileStamp> unread_;
        std::string unread_reason_;
    };

}
