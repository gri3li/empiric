// One action on a resource of a server of TensorFlow: a small graph, made node
// by node, and a session of its own to run it, then both gone. The graph
// recreates the node that declares the resource, so the server finds the same
// one; it is created there if it did not exist, as TensorFlow does.

#pragma once

#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "cmd/empiricd/inner/resources/refused.h"
#include "inner/tf/status.h"
#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tensorflow/core/framework/node_def.pb.h"

namespace empiric::cmd::empiricd::inner::resources {

    class Action {
      public:
        // What a node declares, by its operation.
        enum class Kind {
            kVariable, // VarHandleOp
            kLegacyVariable, // VariableV2
            kTable, // HashTableV2, MutableHashTableV2, MutableHashTableOfTensorsV2
            kIterator, // IteratorV2, Iterator
        };

        // A run that TensorFlow refused for the state of a resource, such as a
        // table not initialized: it has no value yet.
        struct NotReady : ::empiric::inner::tf::Error {
            using ::empiric::inner::tf::Error::Error;
        };

        using Tensor = std::unique_ptr<TF_Tensor, decltype(&TF_DeleteTensor)>;
        using Attrs = std::vector<std::pair<std::string, tensorflow::AttrValue>>;

        // `declaration` must outlive the action. Throws Refused for a node that
        // declares no resource.
        explicit Action(const tensorflow::NodeDef& declaration);

        ~Action();

        Action(const Action&) = delete;
        Action& operator=(const Action&) = delete;

        Kind kind() const { return kind_; }

        // The attribute `name` of the declaration, empty if it has none.
        tensorflow::AttrValue Attr(const std::string& name) const;

        // Adds the node that makes the resource `name` again, as the declaration
        // does: with its attributes, but internal ones such as _class, and with
        // `name` as its shared_name. Throws tf::Error.
        TF_Operation* Declare(const std::string& name);

        // Adds a node of `op` with `inputs` and `attrs`, on the device of the
        // declaration. Throws tf::Error.
        TF_Operation* Add(
            const std::string& op,
            const std::vector<TF_Output>& inputs,
            const Attrs& attrs
        );

        // Runs the graph on `target`: the values of `fetches`, after `targets` are
        // run. Throws NotReady for a resource that has no value yet, tf::Error for
        // another error.
        std::vector<Tensor> Run(
            const std::string& target,
            const std::vector<TF_Output>& fetches,
            const std::vector<TF_Operation*>& targets = {}
        );

      private:
        static Kind KindOf(const tensorflow::NodeDef& declaration);

        const tensorflow::NodeDef& declaration_;
        Kind kind_;
        TF_Graph* graph_;
        TF_Session* session_ = nullptr;
        int count_ = 0;
    };

}
