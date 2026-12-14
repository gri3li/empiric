#include "data/data.h"

#include <memory>
#include <vector>

#include "tensor/tensor.h"
#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tf/status.h"

namespace tfvfs::data {
namespace {

using Tensor = std::unique_ptr<TF_Tensor, decltype(&TF_DeleteTensor)>;

// The attribute `name` of `node`, empty if it has none.
tensorflow::AttrValue Attr(const tensorflow::NodeDef& node, const std::string& name) {
    const auto it = node.attr().find(name);
    return it == node.attr().end() ? tensorflow::AttrValue() : it->second;
}

// A small graph for one action on the server, and a session to run it: made
// node by node, then run, then gone.
class Action {
public:
    Action()
        : graph_(TF_NewGraph()) {}

    ~Action() {
        if (session_) {
            tf::Status status;
            TF_CloseSession(session_, status.get());
            TF_DeleteSession(session_, status.get());
        }
        TF_DeleteGraph(graph_);
    }

    Action(const Action&) = delete;
    Action& operator=(const Action&) = delete;

    // Adds a node of `op` with `inputs`, the attributes `attrs` and the device
    // of `declaration`. Throws tf::Error.
    TF_Operation*
    Add(const std::string& op,
        const std::vector<TF_Output>& inputs,
        const std::vector<std::pair<std::string, tensorflow::AttrValue>>& attrs,
        const tensorflow::NodeDef& declaration) {
        const std::string name = op + std::to_string(count_++);
        TF_OperationDescription* description = TF_NewOperation(graph_, op.c_str(), name.c_str());
        for (const TF_Output& input : inputs) {
            TF_AddInput(description, input);
        }
        tf::Status status;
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
        if (!declaration.device().empty()) {
            TF_SetDevice(description, declaration.device().c_str());
        }
        TF_Operation* operation = TF_FinishOperation(description, status.get());
        status.Check(op);
        return operation;
    }

    // Runs the graph on `target`: the value of `fetch`, or none when there is
    // only `target_op` to run.
    Tensor Run(const std::string& target, TF_Output fetch, TF_Operation* target_op = nullptr) {
        tf::Status status;
        if (!session_) {
            const std::unique_ptr<TF_SessionOptions, decltype(&TF_DeleteSessionOptions)> options(
                TF_NewSessionOptions(),
                TF_DeleteSessionOptions
            );
            TF_SetTarget(options.get(), target.c_str());
            session_ = TF_NewSession(graph_, options.get(), status.get());
            status.Check("session");
        }
        TF_Tensor* value = nullptr;
        const int fetches = target_op ? 0 : 1;
        const int targets = target_op ? 1 : 0;
        TF_SessionRun(
            session_,
            nullptr,
            nullptr,
            nullptr,
            0,
            &fetch,
            &value,
            fetches,
            &target_op,
            targets,
            nullptr,
            status.get()
        );
        status.Check("run");
        return {value, TF_DeleteTensor};
    }

private:
    TF_Graph* graph_;
    TF_Session* session_ = nullptr;
    int count_ = 0;
};

tensorflow::AttrValue String(const std::string& text) {
    tensorflow::AttrValue value;
    value.set_s(text);
    return value;
}

tensorflow::AttrValue Bool(bool flag) {
    tensorflow::AttrValue value;
    value.set_b(flag);
    return value;
}

// The node that makes the resource `name` again in `action`, as `declaration`
// does, with `name` as its shared_name, so that the server finds the same one.
TF_Operation*
Declare(Action& action, const std::string& name, const tensorflow::NodeDef& declaration) {
    return action.Add(
        declaration.op(),
        {},
        {{"container", String(Attr(declaration, "container").s())},
         {"shared_name", String(name)},
         {"dtype", Attr(declaration, "dtype")},
         {"shape", Attr(declaration, "shape")}},
        declaration
    );
}

bool IsResourceVariable(const tensorflow::NodeDef& declaration) {
    if (declaration.op() == "VarHandleOp") {
        return true;
    }
    if (declaration.op() == "VariableV2") {
        return false;
    }
    throw Refused(declaration.name() + ": " + declaration.op() + " declares no resource");
}

} // namespace

std::optional<std::string>
Read(const std::string& target, const std::string& name, const tensorflow::NodeDef& declaration) {
    const bool resource = IsResourceVariable(declaration);
    const tensorflow::AttrValue dtype = Attr(declaration, "dtype");
    Action action;
    TF_Operation* variable = Declare(action, name, declaration);
    // Whether it has a value, then the value: two runs of one session.
    TF_Operation* initialized = resource
        ? action.Add("VarIsInitializedOp", {{variable, 0}}, {}, declaration)
        : action.Add("IsVariableInitialized", {{variable, 0}}, {{"dtype", dtype}}, declaration);
    TF_Operation* value = resource
        ? action.Add("ReadVariableOp", {{variable, 0}}, {{"dtype", dtype}}, declaration)
        : action.Add("Identity", {{variable, 0}}, {{"T", dtype}}, declaration);

    const Tensor has = action.Run(target, {initialized, 0});
    if (!*static_cast<const bool*>(TF_TensorData(has.get()))) {
        return std::nullopt;
    }
    const Tensor tensor = action.Run(target, {value, 0});
    return tensor::Text(tensor.get());
}

void Destroy(
    const std::string& target,
    const std::string& name,
    const tensorflow::NodeDef& declaration
) {
    if (!IsResourceVariable(declaration)) {
        throw Refused(
            declaration.name() + ": TensorFlow destroys a VariableV2 only with its container"
        );
    }
    Action action;
    TF_Operation* variable = Declare(action, name, declaration);
    TF_Operation* destroy = action.Add(
        "DestroyResourceOp",
        {{variable, 0}},
        {{"ignore_lookup_error", Bool(true)}},
        declaration
    );
    action.Run(target, {}, destroy);
}

} // namespace tfvfs::data
