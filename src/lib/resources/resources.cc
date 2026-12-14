#include "resources/resources.h"

#include <algorithm>
#include <memory>
#include <utility>
#include <vector>

#include "tensor/tensor.h"
#include "tensorflow/c/c_api.h"
#include "tensorflow/core/framework/attr_value.pb.h"
#include "tf/status.h"

namespace empiric::resources {
namespace {

using Tensor = std::unique_ptr<TF_Tensor, decltype(&TF_DeleteTensor)>;

// What a node declares, by its operation.
enum class Kind {
    kVariable, // VarHandleOp
    kLegacyVariable, // VariableV2
    kTable, // HashTableV2, MutableHashTableV2, MutableHashTableOfTensorsV2
    kIterator, // IteratorV2, Iterator
};

Kind KindOf(const tensorflow::NodeDef& declaration) {
    const std::string& op = declaration.op();
    if (op == "VarHandleOp") {
        return Kind::kVariable;
    }
    if (op == "VariableV2") {
        return Kind::kLegacyVariable;
    }
    if (op == "HashTableV2" || op == "MutableHashTableV2" || op == "MutableHashTableOfTensorsV2") {
        return Kind::kTable;
    }
    if (op == "IteratorV2" || op == "Iterator") {
        return Kind::kIterator;
    }
    throw Refused(declaration.name() + ": " + op + " declares no resource");
}

// A run that TensorFlow refused for the state of a resource, such as a table
// not initialized: it has no value yet.
struct NotReady : tf::Error {
    using tf::Error::Error;
};

// The attribute `name` of `node`, empty if it has none.
tensorflow::AttrValue Attr(const tensorflow::NodeDef& node, const std::string& name) {
    const auto it = node.attr().find(name);
    return it == node.attr().end() ? tensorflow::AttrValue() : it->second;
}

using Attrs = std::vector<std::pair<std::string, tensorflow::AttrValue>>;

// A small graph for one action on the server, and a session to run it: made
// node by node, then run, then gone.
class Action {
public:
    explicit Action(const tensorflow::NodeDef& declaration)
        : graph_(TF_NewGraph())
        , device_(declaration.device()) {}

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

    // Adds a node of `op` with `inputs` and `attrs`, on the device of the
    // declaration. Throws tf::Error.
    TF_Operation*
    Add(const std::string& op, const std::vector<TF_Output>& inputs, const Attrs& attrs) {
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
        if (!device_.empty()) {
            TF_SetDevice(description, device_.c_str());
        }
        TF_Operation* operation = TF_FinishOperation(description, status.get());
        status.Check(op);
        return operation;
    }

    // Runs the graph on `target`: the values of `fetches`, after `targets` are
    // run. Throws NotReady for a resource that has no value yet, tf::Error for
    // another error.
    std::vector<Tensor>
    Run(const std::string& target,
        const std::vector<TF_Output>& fetches,
        const std::vector<TF_Operation*>& targets = {}) {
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

private:
    TF_Graph* graph_;
    TF_Session* session_ = nullptr;
    std::string device_;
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
// does: with its attributes, but internal ones such as _class, and with `name`
// as its shared_name, so that the server finds the same one.
TF_Operation*
Declare(Action& action, const std::string& name, const tensorflow::NodeDef& declaration) {
    Attrs attrs;
    for (const auto& [key, value] : declaration.attr()) {
        if (!key.starts_with('_') && key != "shared_name" && key != "use_node_name_sharing") {
            attrs.emplace_back(key, value);
        }
    }
    attrs.emplace_back("shared_name", String(name));
    return action.Add(declaration.op(), {}, attrs);
}

// A table: a line per entry, "<key>\t<value>", sorted. None if it was never
// initialized.
std::optional<std::string> ReadTable(
    Action& action,
    const std::string& target,
    TF_Operation* table,
    const tensorflow::NodeDef& declaration
) {
    TF_Operation* exported = action.Add(
        "LookupTableExportV2",
        {{table, 0}},
        {{"Tkeys", Attr(declaration, "key_dtype")}, {"Tvalues", Attr(declaration, "value_dtype")}}
    );
    std::vector<Tensor> tensors;
    try {
        tensors = action.Run(target, {{exported, 0}, {exported, 1}});
    } catch (const NotReady&) {
        return std::nullopt;
    }
    const std::vector<std::string> keys = tensor::Rows(tensors[0].get());
    const std::vector<std::string> values = tensor::Rows(tensors[1].get());
    std::vector<std::string> lines;
    for (size_t i = 0; i < keys.size() && i < values.size(); ++i) {
        lines.push_back(keys[i] + "\t" + values[i] + "\n");
    }
    std::sort(lines.begin(), lines.end());
    std::string text;
    for (const std::string& line : lines) {
        text += line;
    }
    return text;
}

// A variable: none if it has no value. Whether it has one, then the value: two
// runs of one session.
std::optional<std::string> ReadVariable(
    Action& action,
    const std::string& target,
    TF_Operation* variable,
    const tensorflow::NodeDef& declaration
) {
    const tensorflow::AttrValue dtype = Attr(declaration, "dtype");
    const bool handle = KindOf(declaration) == Kind::kVariable;
    TF_Operation* initialized = handle
        ? action.Add("VarIsInitializedOp", {{variable, 0}}, {})
        : action.Add("IsVariableInitialized", {{variable, 0}}, {{"dtype", dtype}});
    TF_Operation* value = handle ? action.Add("ReadVariableOp", {{variable, 0}}, {{"dtype", dtype}})
                                 : action.Add("Identity", {{variable, 0}}, {{"T", dtype}});
    const std::vector<Tensor> has = action.Run(target, {{initialized, 0}});
    if (!*static_cast<const bool*>(TF_TensorData(has[0].get()))) {
        return std::nullopt;
    }
    const std::vector<Tensor> tensors = action.Run(target, {{value, 0}});
    return tensor::Text(tensors[0].get());
}

} // namespace

std::optional<std::string>
Read(const std::string& target, const std::string& name, const tensorflow::NodeDef& declaration) {
    const Kind kind = KindOf(declaration);
    if (kind == Kind::kIterator) {
        throw Refused(declaration.name() + ": reading an iterator would move it");
    }
    Action action(declaration);
    TF_Operation* resource = Declare(action, name, declaration);
    return kind == Kind::kTable ? ReadTable(action, target, resource, declaration)
                                : ReadVariable(action, target, resource, declaration);
}

void Destroy(
    const std::string& target,
    const std::string& name,
    const tensorflow::NodeDef& declaration
) {
    if (KindOf(declaration) == Kind::kLegacyVariable) {
        throw Refused(
            declaration.name() + ": TensorFlow destroys a VariableV2 only with its container"
        );
    }
    Action action(declaration);
    TF_Operation* resource = Declare(action, name, declaration);
    TF_Operation* destroy =
        action.Add("DestroyResourceOp", {{resource, 0}}, {{"ignore_lookup_error", Bool(true)}});
    action.Run(target, {}, {destroy});
}

} // namespace empiric::resources
