#include "cmd/empiricd/inner/graph/committer.h"

#include <cerrno>
#include <stdexcept>
#include <thread>
#include <utility>

#include "cmd/empiricd/inner/graph/change_error.h"
#include "inner/definition/area.h"
#include "tensorflow/core/framework/function.h"
#include "tensorflow/core/framework/node_def_util.h"

namespace empiric::cmd::empiricd::inner::graph {

    using ::empiric::inner::definition::Area;

    Committer::Committer(
        Store& store,
        std::string path,
        const ::empiric::inner::source::Loader& loader,
        const ::empiric::inner::definition::TextFormatter& text_formatter,
        const ::empiric::inner::definition::Validator& validator,
        const ::empiric::inner::definition::Completer& completer,
        const ::empiric::inner::definition::NodeChecker& node_checker,
        const ::empiric::inner::source::Saver& saver,
        const ::empiric::inner::log::Logger& logger,
        Saved saved
    )
        : store_(store)
        , path_(std::move(path))
        , text_formatter_(text_formatter)
        , validator_(validator)
        , completer_(completer)
        , node_checker_(node_checker)
        , loader_(loader)
        , saver_(saver)
        , logger_(logger)
        , saved_(std::move(saved))
        , stamp_(store.stamp()) {}

    void Committer::Commit(const Edit& edit) {
        const std::lock_guard writer(writer_);
        Finish([&](tensorflow::GraphDef& def) {
            edit(def);
            completer_.Complete(def);
        });
    }

    void Committer::CommitNode(
        const Edit& edit,
        const std::string& name,
        const std::string& function
    ) {
        const std::lock_guard writer(writer_);
        Finish([&](tensorflow::GraphDef& def) {
            edit(def);
            completer_.Complete(def);
            const tensorflow::FunctionLibraryDefinition ops(
                tensorflow::OpRegistry::Global(),
                def.library()
            );
            const Area area = Area::Of(def, function);
            tensorflow::NodeDef& node = *area.nodes->Mutable(area.Find(name));
            const tensorflow::OpDef* op = nullptr;
            // A body is kept as written.
            if (function.empty() && ops.LookUpOpDef(node.op(), &op).ok()) {
                tensorflow::AddDefaultsToNodeDef(*op, &node);
            }
            Check(node, ops, !function.empty());
        });
    }

    void Committer::Touch(const std::string& name, const std::string& function, int64_t time) {
        // Not during a change, which has a copy of the times.
        const std::lock_guard writer(writer_);
        const Graph& graph = store_.graph();
        const auto it = graph.functions.find(function);
        if (!function.empty() && it == graph.functions.end()) {
            throw ChangeError(ENOENT, "no function " + function);
        }
        if (!(function.empty() ? graph.nodes : it->second.nodes).contains(name)) {
            throw ChangeError(ENOENT, "no node " + name);
        }
        store_.Touch(name, function, time);
    }

    void Committer::Finish(const Edit& edit) {
        for (int i = 0; i < kTries; ++i) {
            try {
                Reload();
            } catch (const std::runtime_error& error) {
                throw ChangeError(EIO, error.what());
            }
            tensorflow::GraphDef def = store_.graph().def;
            try {
                edit(def);
            } catch (const ::empiric::inner::definition::EditError& error) {
                throw ChangeError(Code(error.fault), error.what());
            }
            // The same text written again saves nothing.
            if (SavedText(def) == SavedText(store_.graph().def)) {
                return;
            }
            std::optional<::empiric::inner::source::Stamp> saved;
            try {
                saved = saver_.Save(def, path_, stamp_);
            } catch (const std::exception& error) {
                throw ChangeError(EIO, std::string("save: ") + error.what());
            }
            if (!saved) {
                continue; // changed since Reload(): the edit again, of what is there now
            }
            store_.Swap(def, NodeTimes::Now());
            Know(saved);
            // Under writer_, so in the order of the saves; the store changes only
            // here and in Reload().
            if (saved_) {
                saved_(store_.graph().def);
            }

            return;
        }
        throw ChangeError(EIO, path_ + ": another program goes on changing it");
    }

    void Committer::Refresh() {
        const std::optional<::empiric::inner::source::Stamp> now =
            ::empiric::inner::source::Stamp::Of(path_);
        if (Known(now)) {
            return;
        }
        {
            const std::lock_guard lock(stamp_mutex_);
            if (!now || now == unread_) {
                return;
            }
        }
        const std::lock_guard writer(writer_);
        try {
            Reload();
        } catch (const std::runtime_error& error) {
            logger_.Error(error.what());
        }
    }

    void Committer::Reload() {
        if (Known(::empiric::inner::source::Stamp::Of(path_))) {
            return;
        }
        const std::optional<::empiric::inner::source::Stamp> stamp = Settled();
        if (!stamp || Known(stamp)) {
            Know(stamp);

            return;
        }
        if (stamp == unread_) {
            throw std::runtime_error(unread_reason_);
        }
        tensorflow::GraphDef next;
        try {
            next = loader_.Load(path_);
            validator_.Check(next);
        } catch (const std::runtime_error& error) {
            std::string reason = error.what();
            if (!reason.starts_with(path_)) {
                reason = path_ + ": " + reason;
            }
            const std::lock_guard lock(stamp_mutex_);
            unread_ = stamp;
            unread_reason_ = reason +
                "\nanother program has changed the file: the mount shows the graph before "
                "that, and changes are refused until the file is a graph again";
            throw std::runtime_error(unread_reason_);
        }
        const bool changed = SavedText(next) != SavedText(store_.graph().def);
        if (changed) {
            store_.Swap(next, NodeTimes::Now());
        }
        Know(stamp);
        if (changed) {
            logger_.Info("read " + path_ + " anew: another program has changed it");
            if (saved_) {
                saved_(store_.graph().def);
            }
        }
    }

    std::optional<::empiric::inner::source::Stamp> Committer::Settled() const {
        std::optional<::empiric::inner::source::Stamp> last = ::empiric::inner::source::Stamp::Of(
            path_
        );
        for (int i = 0; i < kSettleSteps; ++i) {
            std::this_thread::sleep_for(kSettleStep);
            const std::optional<::empiric::inner::source::Stamp> next =
                ::empiric::inner::source::Stamp::Of(path_);
            if (next == last) {
                return next;
            }
            last = next;
        }
        throw std::runtime_error(path_ + ": another program is writing it");
    }

    bool Committer::Known(const std::optional<::empiric::inner::source::Stamp>& stamp) const {
        const std::lock_guard lock(stamp_mutex_);

        return stamp == stamp_;
    }

    void Committer::Know(const std::optional<::empiric::inner::source::Stamp>& stamp) {
        const std::lock_guard lock(stamp_mutex_);
        stamp_ = stamp;
        unread_.reset();
    }

    void Committer::Check(
        const tensorflow::NodeDef& node,
        const tensorflow::OpRegistryInterface& ops,
        bool body
    ) const {
        std::string message;
        for (const std::string& wrong : node_checker_.Check(node, ops, body)) {
            message += (message.empty() ? "" : "\n") + node.name();
            message.append(": ").append(wrong);
        }
        if (!message.empty()) {
            throw ChangeError(EINVAL, message);
        }
    }

    int Committer::Code(::empiric::inner::definition::Fault fault) {
        switch (fault) {
            case ::empiric::inner::definition::Fault::kNotFound:
                return ENOENT;
            case ::empiric::inner::definition::Fault::kExists:
                return EEXIST;
            case ::empiric::inner::definition::Fault::kNotEmpty:
                return ENOTEMPTY;
            case ::empiric::inner::definition::Fault::kInvalid:
                break;
        }

        return EINVAL;
    }

    std::string Committer::SavedText(const tensorflow::GraphDef& def) const {
        return text_formatter_.Graph(def);
    }

}
