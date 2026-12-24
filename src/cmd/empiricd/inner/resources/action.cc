#include "cmd/empiricd/inner/resources/action.h"

namespace empiric::cmd::empiricd::inner::resources {

    Action::Action(const tensorflow::NodeDef& declaration)
        : declaration_(declaration)
        , kind_(KindOf(declaration))
        , graph_(TF_NewGraph()) {}

    Action::~Action() {
        if (session_) {
            ::empiric::inner::tf::Status status;
            TF_CloseSession(session_, status.get());
            TF_DeleteSession(session_, status.get());
        }
        TF_DeleteGraph(graph_);
    }

    tensorflow::AttrValue Action::Attr(const std::string& name) const {
        const auto it = declaration_.attr().find(name);

        return it == declaration_.attr().end() ? tensorflow::AttrValue() : it->second;
    }

    TF_Operation* Action::Declare(const std::string& name) {
        Attrs attrs;
        for (const auto& [key, value] : declaration_.attr()) {
            if (!key.starts_with('_') && key != "shared_name" && key != "use_node_name_sharing") {
                attrs.emplace_back(key, value);
            }
        }
        tensorflow::AttrValue shared;
        shared.set_s(name);
        attrs.emplace_back("shared_name", shared);

        return Add(declaration_.op(), {}, attrs);
    }

    TF_Operation* Action::Add(
        const std::string& op,
        const std::vector<TF_Output>& inputs,
        const Attrs& attrs
    ) {
        const std::string name = op + std::to_string(count_++);
        TF_OperationDescription* description = TF_NewOperation(graph_, op.c_str(), name.c_str());
        for (const TF_Output& input : inputs) {
            TF_AddInput(description, input);
        }
        ::empiric::inner::tf::Status status;
        for (const auto& [key, value] : attrs) {
            const std::string bytes = value.SerializeAsString();
            TF_SetAttrValueProto(
                description,
                key.c_str(),
                bytes.data(),
                bytes.size(),
                status.get()
            );
            std::string what = op;
            what.append(" ").append(key);
            status.Check(what);
        }
        if (!declaration_.device().empty()) {
            TF_SetDevice(description, declaration_.device().c_str());
        }
        TF_Operation* operation = TF_FinishOperation(description, status.get());
        status.Check(op);

        return operation;
    }

    std::vector<Action::Tensor> Action::Run(
        const std::string& target,
        const std::vector<TF_Output>& fetches,
        const std::vector<TF_Operation*>& targets
    ) {
        ::empiric::inner::tf::Status status;
        if (!session_) {
            const std::unique_ptr<TF_SessionOptions, decltype(&TF_DeleteSessionOptions)> options(
                TF_NewSessionOptions(),
                TF_DeleteSessionOptions
            );
            TF_SetTarget(options.get(), target.c_str());
            session_ = TF_NewSession(graph_, options.get(), status.get());
            status.Check("session");
        }
        std::vector<TF_Tensor*> values(fetches.size(), nullptr);
        TF_SessionRun(
            session_,
            nullptr,
            nullptr,
            nullptr,
            0,
            fetches.data(),
            values.data(),
            static_cast<int>(fetches.size()),
            targets.data(),
            static_cast<int>(targets.size()),
            nullptr,
            status.get()
        );
        // A variable not initialized gives FAILED_PRECONDITION, a HashTableV2
        // ABORTED.
        const TF_Code code = TF_GetCode(status.get());
        if (code == TF_FAILED_PRECONDITION || code == TF_ABORTED) {
            throw NotReady(std::string("run: ") + TF_Message(status.get()));
        }
        status.Check("run");
        std::vector<Tensor> tensors;
        tensors.reserve(values.size());
        for (TF_Tensor* value : values) {
            tensors.emplace_back(value, TF_DeleteTensor);
        }

        return tensors;
    }

    Action::Kind Action::KindOf(const tensorflow::NodeDef& declaration) {
        const std::string& op = declaration.op();
        if (op == "VarHandleOp") {
            return Kind::kVariable;
        }
        if (op == "VariableV2") {
            return Kind::kLegacyVariable;
        }
        if (op == "HashTableV2" || op == "MutableHashTableV2" ||
            op == "MutableHashTableOfTensorsV2") {
            return Kind::kTable;
        }
        if (op == "IteratorV2" || op == "Iterator") {
            return Kind::kIterator;
        }
        throw Refused(declaration.name() + ": " + op + " declares no resource");
    }

}
