#include "cmd/empiric/handlers/node/inner/run_session.h"

#include <CLI/CLI.hpp>
#include <charconv>

#include "inner/tf/status.h"

namespace empiric::cmd::empiric::handlers::node {

    RunSession::Handle::~Handle() {
        const std::lock_guard lock(mutex_);
        Close();
        ::empiric::inner::tf::Status status;
        TF_DeleteSession(session_, status.get());
    }

    void RunSession::Handle::Close() {
        if (!closed_) {
            ::empiric::inner::tf::Status status;
            TF_CloseSession(session_, status.get());
            closed_ = true;
        }
    }

    RunSession::RunSession(const tensorflow::GraphDef& def, const std::string& server)
        : graph_(TF_NewGraph()) {
        const std::string bytes = def.SerializeAsString();
        const std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)> buffer(
            TF_NewBufferFromString(bytes.data(), bytes.size()),
            TF_DeleteBuffer
        );
        const std::unique_ptr<TF_ImportGraphDefOptions, decltype(&TF_DeleteImportGraphDefOptions)>
            options(TF_NewImportGraphDefOptions(), TF_DeleteImportGraphDefOptions);
        ::empiric::inner::tf::Status status;
        TF_GraphImportGraphDef(graph_, buffer.get(), options.get(), status.get());
        status.Check("graph.pbtxt");
        const std::unique_ptr<TF_SessionOptions, decltype(&TF_DeleteSessionOptions)> session(
            TF_NewSessionOptions(),
            TF_DeleteSessionOptions
        );
        TF_SetTarget(session.get(), server.c_str());
        TF_Session* made = TF_NewSession(graph_, session.get(), status.get());
        status.Check("session");
        handle_ = std::make_shared<Handle>(made);
    }

    RunSession::~RunSession() {
        // Under the lock of the session: while a signal closes it, the run waits
        // here and says nothing of its cancelled step.
        handle_->CloseAnd([] {});
        handle_.reset();
        TF_DeleteGraph(graph_);
    }

    TF_Operation* RunSession::Operation(const std::string& name) const {
        TF_Operation* op = TF_GraphOperationByName(graph_, name.c_str());
        if (!op) {
            throw CLI::ValidationError("no node " + name);
        }

        return op;
    }

    void RunSession::Name(
        const std::string& name,
        std::vector<TF_Output>& outputs,
        std::vector<TF_Operation*>& targets
    ) const {
        if (name.starts_with('^')) {
            targets.push_back(Operation(name.substr(1)));

            return;
        }
        const size_t colon = name.find(':');
        TF_Operation* op = Operation(name.substr(0, colon));
        if (colon != std::string::npos) {
            int index = 0;
            const char* end = name.data() + name.size();
            const auto [rest, error] = std::from_chars(name.data() + colon + 1, end, index);
            if (error != std::errc() || rest != end || index < 0 ||
                index >= TF_OperationNumOutputs(op)) {
                throw CLI::ValidationError("no output " + name);
            }
            outputs.push_back({op, index});

            return;
        }
        const int count = TF_OperationNumOutputs(op);
        if (count == 0) {
            targets.push_back(op);
        }
        for (int i = 0; i < count; ++i) {
            outputs.push_back({op, i});
        }
    }

    std::vector<::empiric::inner::tensor::Tensor> RunSession::Run(
        const std::vector<TF_Output>& inputs,
        const std::vector<TF_Tensor*>& values,
        const std::vector<TF_Output>& outputs,
        const std::vector<TF_Operation*>& targets
    ) const {
        std::vector<TF_Tensor*> results(outputs.size(), nullptr);
        ::empiric::inner::tf::Status status;
        TF_SessionRun(
            handle_->get(),
            nullptr,
            inputs.data(),
            values.data(),
            static_cast<int>(inputs.size()),
            outputs.data(),
            results.data(),
            static_cast<int>(outputs.size()),
            targets.data(),
            static_cast<int>(targets.size()),
            nullptr,
            status.get()
        );
        status.Check("run");
        std::vector<::empiric::inner::tensor::Tensor> tensors;
        tensors.reserve(results.size());
        for (TF_Tensor* result : results) {
            tensors.emplace_back(result, TF_DeleteTensor);
        }

        return tensors;
    }

}
