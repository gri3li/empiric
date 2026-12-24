// A session on the server of a mount with its graph imported once, on which
// empiric node run runs. It is closed once: by the end of the run, or by a
// signal on another thread while the run goes on (node_run_signal_watcher.h).

#pragma once

#include <memory>
#include <mutex>
#include <string>
#include <vector>

#include "inner/tensor/tensor.h"
#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class RunSession {
      public:
        // The TensorFlow session, shared with what may close it.
        class Handle {
          public:
            explicit Handle(TF_Session* session)
                : session_(session) {}

            ~Handle();

            Handle(const Handle&) = delete;
            Handle& operator=(const Handle&) = delete;

            TF_Session* get() const { return session_; }

            // Closes the session, and so cancels its step, then calls `then` with
            // the session closed for good: nothing runs on it after.
            template <class Then>
            void CloseAnd(const Then& then) {
                const std::lock_guard lock(mutex_);
                Close();
                then();
            }

          private:
            void Close();

            std::mutex mutex_;
            TF_Session* session_;
            bool closed_ = false;
        };

        // Imports `def` and opens a session on `server`.
        RunSession(const tensorflow::GraphDef& def, const std::string& server);

        ~RunSession();

        RunSession(const RunSession&) = delete;
        RunSession& operator=(const RunSession&) = delete;

        const std::shared_ptr<Handle>& handle() const { return handle_; }

        TF_Graph* graph() const { return graph_; }

        // The operation `name`. Throws CLI::ValidationError: a wrong name is a
        // wrong command line.
        TF_Operation* Operation(const std::string& name) const;

        // The outputs named as in an input of a NodeDef: "x:1" is one output,
        // "x" all the outputs of x. "^x" or a node with no outputs goes to
        // `targets`.
        void Name(
            const std::string& name,
            std::vector<TF_Output>& outputs,
            std::vector<TF_Operation*>& targets
        ) const;

        // One step: `values` fed to `inputs`; the tensors of `outputs`.
        std::vector<::empiric::inner::tensor::Tensor> Run(
            const std::vector<TF_Output>& inputs,
            const std::vector<TF_Tensor*>& values,
            const std::vector<TF_Output>& outputs,
            const std::vector<TF_Operation*>& targets
        ) const;

      private:
        TF_Graph* graph_;
        std::shared_ptr<Handle> handle_;
    };

}
