#include "cmd/empiricd/inner/graph/committer.h"

#include <cerrno>
#include <shared_mutex>
#include <utility>

#include "cmd/empiricd/inner/graph/change_error.h"
#include "inner/definition/checked.h"
#include "inner/definition/edit_error.h"
#include "inner/definition/function_checker.h"
#include "inner/definition/node_editor.h"
#include "inner/definition/text_formatter.h"
#include "inner/definition/times.h"
#include "inner/definition/validator.h"
#include "inner/tf/status.h"

namespace empiric::cmd::empiricd::inner::graph {

    Committer::Committer(
        Store& store,
        const KeepRemover& keeps,
        std::string path,
        const ::empiric::inner::definition::TextFormatter& text_formatter,
        const ::empiric::inner::definition::NodeEditor& node_editor,
        const ::empiric::inner::definition::Validator& validator,
        const ::empiric::inner::definition::FunctionChecker& function_checker,
        const Saver& saver,
        const Stamper& stamper,
        Saved saved
    )
        : store_(store)
        , keeps_(keeps)
        , path_(std::move(path))
        , text_formatter_(text_formatter)
        , node_editor_(node_editor)
        , validator_(validator)
        , function_checker_(function_checker)
        , saver_(saver)
        , stamper_(stamper)
        , saved_(std::move(saved)) {
        try {
            checked_ = std::make_unique<::empiric::inner::definition::Checked>(store_.graph().def);
        } catch (const ::empiric::inner::tf::Error& error) {
            read_only_ = error.what();
        }
    }

    void Committer::Commit(const Edit& edit, const std::string& function) {
        const std::lock_guard writer(writer_);
        RequireChecked();
        tensorflow::GraphDef def = store_.graph().def;
        Structural([&] { edit(def); });
        std::unique_ptr<::empiric::inner::definition::Checked> next;
        try {
            next = std::make_unique<::empiric::inner::definition::Checked>(def);
            if (!function.empty()) {
                function_checker_.Check(def, function);
            }
        } catch (const ::empiric::inner::tf::Error& error) {
            throw ChangeError(EINVAL, error.what());
        }
        Finish(def, std::move(next));
    }

    void Committer::PutNode(const tensorflow::NodeDef& node) {
        const std::lock_guard writer(writer_);
        RequireChecked();
        tensorflow::GraphDef def = store_.graph().def;
        Structural([&] { node_editor_.Put(def, node); });
        const bool removed = keeps_.Remove(def, node.name());

        std::unique_ptr<::empiric::inner::definition::Checked> next;
        tensorflow::NodeDef canonical;
        if (!store_.graph().nodes.contains(node.name()) && !removed) {
            // A new node goes into the checked graph as it is: no new one is made.
            try {
                canonical = checked_->Extend(node);
            } catch (const ::empiric::inner::tf::Error& error) {
                if (checked_->Has(node.name())) {
                    checked_ = std::make_unique<::empiric::inner::definition::Checked>(
                        store_.graph().def
                    );
                }
                throw ChangeError(EINVAL, error.what());
            }
        } else {
            // A node in place of another, or one that took the place of a .keep,
            // which Extend() cannot remove: TensorFlow fills its attributes as for
            // a new one, then checks the whole graph in a new checked graph.
            try {
                Structural([&] { node_editor_.Put(def, checked_->Complete(node)); });
                next = std::make_unique<::empiric::inner::definition::Checked>(def);
                canonical = next->Canonical(node.name());
            } catch (const ::empiric::inner::tf::Error& error) {
                throw ChangeError(EINVAL, error.what());
            }
        }
        node_editor_.Put(def, canonical);
        Finish(def, std::move(next));
    }

    void Committer::PutGraph(const tensorflow::GraphDef& def) {
        Commit([&](tensorflow::GraphDef& current) {
            validator_.Check(def);
            current = def;
        });
    }

    void Committer::CommitUnchecked(const Edit& edit) {
        const std::lock_guard writer(writer_);
        RequireChecked();
        tensorflow::GraphDef def = store_.graph().def;
        edit(def);
        Finish(def, nullptr);
    }

    void Committer::Finish(
        tensorflow::GraphDef& def,
        std::unique_ptr<::empiric::inner::definition::Checked> next
    ) {
        const int64_t now = ::empiric::inner::definition::Times::Now();
        stamper_.Stamp(def, store_.graph().def, now);
        // The file and TensorBoard get the graph without nodes/tmp/: a change of
        // temporary nodes alone saves nothing.
        const bool persistent = SavedText(def) != SavedText(store_.graph().def);
        try {
            if (persistent) {
                saver_.Save(Saver::Persistent(def), path_);
            }
        } catch (const std::exception& error) {
            if (!next) {
                // Extend() put a node into the checked graph: make it as saved.
                checked_ = std::make_unique<::empiric::inner::definition::Checked>(
                    store_.graph().def
                );
            }
            throw ChangeError(EIO, std::string("save: ") + error.what());
        }
        store_.Swap(def, now);
        if (next) {
            checked_ = std::move(next);
        }
        // Under writer_, so in the order of the saves; the store changes only here.
        if (saved_ && persistent) {
            saved_(Saver::Persistent(store_.graph().def));
        }
    }

    void Committer::RequireChecked() const {
        if (!checked_) {
            throw ChangeError(EROFS, "the graph is read-only: " + read_only_);
        }
    }

    void Committer::Structural(const std::function<void()>& edit) {
        try {
            edit();
        } catch (const ::empiric::inner::definition::EditError& error) {
            throw ChangeError(Code(error.fault), error.what());
        }
    }

    int Committer::Code(::empiric::inner::definition::Fault fault) {
        switch (fault) {
            case ::empiric::inner::definition::Fault::kNotFound:
                return ENOENT;
            case ::empiric::inner::definition::Fault::kExists:
                return EEXIST;
            case ::empiric::inner::definition::Fault::kInUse:
                return EBUSY;
            case ::empiric::inner::definition::Fault::kNotEmpty:
                return ENOTEMPTY;
            case ::empiric::inner::definition::Fault::kInvalid:
                break;
        }

        return EINVAL;
    }

    std::string Committer::SavedText(const tensorflow::GraphDef& def) const {
        return text_formatter_.Graph(Saver::Persistent(def), true);
    }

}
