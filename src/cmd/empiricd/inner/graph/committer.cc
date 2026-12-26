#include "cmd/empiricd/inner/graph/committer.h"

#include <cerrno>
#include <map>
#include <utility>

#include "cmd/empiricd/inner/graph/change_error.h"
#include "google/protobuf/util/message_differencer.h"
#include "inner/definition/area.h"
#include "inner/definition/times.h"
#include "tensorflow/core/framework/function.h"
#include "tensorflow/core/framework/node_def_util.h"

namespace empiric::cmd::empiricd::inner::graph {

    using ::empiric::inner::definition::Area;
    using ::empiric::inner::definition::Times;

    Committer::Committer(
        Store& store,
        std::string path,
        const ::empiric::inner::definition::TextFormatter& text_formatter,
        const ::empiric::inner::definition::Validator& validator,
        const ::empiric::inner::definition::Completer& completer,
        const ::empiric::inner::definition::NodeChecker& node_checker,
        const Saver& saver,
        const Stamper& stamper,
        Saved saved
    )
        : store_(store)
        , path_(std::move(path))
        , text_formatter_(text_formatter)
        , validator_(validator)
        , completer_(completer)
        , node_checker_(node_checker)
        , saver_(saver)
        , stamper_(stamper)
        , saved_(std::move(saved)) {}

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

    void Committer::PutGraph(const tensorflow::GraphDef& def) {
        const std::lock_guard writer(writer_);
        Finish([&](tensorflow::GraphDef& current) {
            validator_.Check(def);
            const tensorflow::GraphDef before = std::exchange(current, def);
            completer_.Complete(current);
            const tensorflow::FunctionLibraryDefinition ops(
                tensorflow::OpRegistry::Global(),
                current.library()
            );
            CheckChanged(current.node(), before.node(), ops, false);
            std::map<std::string, const tensorflow::FunctionDef*> functions;
            for (const tensorflow::FunctionDef& function : before.library().function()) {
                functions[function.signature().name()] = &function;
            }
            const google::protobuf::RepeatedPtrField<tensorflow::NodeDef> none;
            for (const tensorflow::FunctionDef& function : current.library().function()) {
                const auto it = functions.find(function.signature().name());
                CheckChanged(
                    function.node_def(),
                    it == functions.end() ? none : it->second->node_def(),
                    ops,
                    true
                );
            }
        });
    }

    void Committer::CommitAsIs(const Edit& edit) {
        const std::lock_guard writer(writer_);
        Finish(edit);
    }

    void Committer::Finish(const Edit& edit) {
        tensorflow::GraphDef def = store_.graph().def;
        try {
            edit(def);
        } catch (const ::empiric::inner::definition::EditError& error) {
            throw ChangeError(Code(error.fault), error.what());
        }
        const int64_t now = Times::Now();
        stamper_.Stamp(def, store_.graph().def, now);
        // The same text written again saves nothing.
        const bool changed = SavedText(def) != SavedText(store_.graph().def);
        try {
            if (changed) {
                saver_.Save(def, path_);
            }
        } catch (const std::exception& error) {
            throw ChangeError(EIO, std::string("save: ") + error.what());
        }
        store_.Swap(def, now);
        // Under writer_, so in the order of the saves; the store changes only here.
        if (saved_ && changed) {
            saved_(store_.graph().def);
        }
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

    void Committer::CheckChanged(
        const google::protobuf::RepeatedPtrField<tensorflow::NodeDef>& nodes,
        const google::protobuf::RepeatedPtrField<tensorflow::NodeDef>& before,
        const tensorflow::OpRegistryInterface& ops,
        bool body
    ) const {
        std::map<std::string, const tensorflow::NodeDef*> old;
        for (const tensorflow::NodeDef& node : before) {
            old[node.name()] = &node;
        }
        for (const tensorflow::NodeDef& node : nodes) {
            const auto it = old.find(node.name());
            if (it != old.end()) {
                tensorflow::NodeDef a = node;
                tensorflow::NodeDef b = *it->second;
                Times::Remove(a);
                Times::Remove(b);
                if (google::protobuf::util::MessageDifferencer::Equals(a, b)) {
                    continue;
                }
            }
            Check(node, ops, body);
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
        return text_formatter_.Graph(def, true);
    }

}
