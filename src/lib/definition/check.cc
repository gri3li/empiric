#include "definition/check.h"

#include <algorithm>
#include <charconv>
#include <map>
#include <memory>
#include <utility>
#include <vector>

#include "inner/definition/input.h"
#include "inner/definition/node_editor.h"
#include "inner/definition/validator.h"
#include "inner/layout/location.h"
#include "inner/tf/status.h"
#include "tensorflow/core/framework/op_def.pb.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::definition {
namespace {

using Buffer = std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)>;

Buffer NewBuffer() {
    return Buffer(TF_NewBuffer(), TF_DeleteBuffer);
}

// The output of `input`, "x" or "x:1"; throws when there is no node x or the
// number is not one.
TF_Output Output(TF_Graph* graph, const std::string& node_name, const std::string& input) {
    TF_Operation* op =
        TF_GraphOperationByName(graph, inner::definition::Input::Node(input).c_str());
    if (!op) {
        throw inner::tf::Error(node_name + ": no node " + inner::definition::Input::Node(input));
    }
    const size_t colon = input.find(':');
    if (colon == std::string::npos) {
        return {op, 0};
    }
    int index = 0;
    const char* end = input.data() + input.size();
    const auto [rest, error] = std::from_chars(input.data() + colon + 1, end, index);
    if (error != std::errc() || rest != end || index < 0) {
        throw inner::tf::Error(node_name + ": a bad input " + input);
    }
    return {op, index};
}

// How many of the inputs of `node` each argument of `def` takes: 1, the size
// of a list by its attribute, or the rest of the inputs for the one list
// without its attribute, as in AddN(x, y, z).
std::vector<int>
ArgumentSizes(const tensorflow::OpDef& def, const tensorflow::NodeDef& node, int inputs) {
    std::vector<int> sizes(def.input_arg_size(), 1);
    int known = 0;
    int unknown = -1;
    for (int i = 0; i < def.input_arg_size(); ++i) {
        const tensorflow::OpDef::ArgDef& arg = def.input_arg(i);
        const std::string& attr =
            !arg.number_attr().empty() ? arg.number_attr() : arg.type_list_attr();
        if (attr.empty()) {
            known += 1;
            continue;
        }
        const auto it = node.attr().find(attr);
        if (it != node.attr().end()) {
            sizes[i] = !arg.number_attr().empty() ? static_cast<int>(it->second.i())
                                                  : it->second.list().type_size();
            known += sizes[i];
        } else if (unknown < 0) {
            unknown = i;
        } else {
            throw inner::tf::Error(
                node.name() + ": two lists of inputs without their sizes: set " + attr
            );
        }
    }
    if (unknown >= 0) {
        sizes[unknown] = inputs - known;
        known = inputs;
    }
    if (known != inputs || (unknown >= 0 && sizes[unknown] < 0)) {
        throw inner::tf::Error(
            node.name() + ": " + node.op() + " takes " + std::to_string(known) +
            " inputs, the node has " + std::to_string(inputs)
        );
    }
    return sizes;
}

tensorflow::NodeDef CanonicalOf(TF_Graph* graph, const std::string& name) {
    TF_Operation* op = TF_GraphOperationByName(graph, name.c_str());
    if (!op) {
        throw inner::tf::Error("no node " + name);
    }
    inner::tf::Status status;
    Buffer buffer = NewBuffer();
    TF_OperationToNodeDef(op, buffer.get(), status.get());
    status.Check(name);
    tensorflow::NodeDef node;
    node.ParseFromArray(buffer->data, static_cast<int>(buffer->length));
    return node;
}

// The operations of the graph for those of a scratch graph that stand in
// for them, as Complete() makes: a placeholder for each input.
using Real = std::map<TF_Operation*, TF_Operation*>;

TF_Operation* RealOf(const Real& real, TF_Operation* op) {
    const auto it = real.find(op);
    return it == real.end() ? op : it->second;
}

// The name of a type as a user writes it: float, int32.
std::string TypeName(TF_DataType type) {
    return tensorflow::DataTypeString(static_cast<tensorflow::DataType>(type));
}

// What to do about the input `op` of the wrong type, `want`: a node with a
// dtype of its own, such as a Const or a Placeholder, takes another; the
// output of another op needs a Cast.
std::string TypeHint(TF_Operation* op, TF_DataType want) {
    const std::string name = TF_OperationName(op);
    const std::string type = TypeName(want);
    inner::tf::Status status;
    const TF_AttrMetadata dtype = TF_OperationGetAttrMetadata(op, "dtype", status.get());
    if (TF_GetCode(status.get()) == TF_OK && dtype.type == TF_ATTR_TYPE && dtype.is_list == 0) {
        return "hint: empiric node ch " + inner::layout::Location::NodePath("", name) +
            " --attr dtype=" + type;
    }
    return "hint: a Cast of it: empiric node mk " +
        inner::layout::Location::NodePath("", name + "_" + type) + " Cast --input " + name +
        " --attr DstT=" + type;
}

// Checks that the inputs of `node` agree on the types of `def`, before
// TensorFlow does, which names the whole OpDef: a type of an argument, an
// attribute given, or else the first input of an attribute, sets it.
void CheckTypes(
    const tensorflow::OpDef& def,
    const tensorflow::NodeDef& node,
    const std::vector<std::vector<TF_Output>>& arguments,
    const Real& real
) {
    // By attribute: its type, and the input that set it, if one did.
    std::map<std::string, std::pair<TF_DataType, TF_Operation*>> set;
    for (const auto& [name, value] : node.attr()) {
        if (value.value_case() == tensorflow::AttrValue::kType) {
            set[name] = {static_cast<TF_DataType>(value.type()), nullptr};
        }
    }
    for (int i = 0; i < def.input_arg_size(); ++i) {
        const tensorflow::OpDef::ArgDef& arg = def.input_arg(i);
        for (const TF_Output& output : arguments[i]) {
            TF_DataType type = TF_OperationOutputType(output);
            // A reference of a VariableV2 is of its type.
            if (type > 100) {
                type = static_cast<TF_DataType>(type - 100);
            }
            TF_Operation* op = RealOf(real, output.oper);
            const std::string input = TF_OperationName(op);
            if (arg.type() != tensorflow::DT_INVALID) {
                const auto want = static_cast<TF_DataType>(arg.type());
                if (type != want) {
                    throw inner::tf::Error(
                        node.name() + ": " + node.op() + " takes " + TypeName(want) + " as " +
                        arg.name() + ", " + input + " is " + TypeName(type) + "\n" +
                        TypeHint(op, want)
                    );
                }
                continue;
            }
            const std::string& attr = arg.type_attr();
            if (attr.empty()) {
                continue; // a list of types: TensorFlow checks it
            }
            const auto it = set.find(attr);
            if (it == set.end()) {
                set[attr] = {type, op};
                continue;
            }
            const auto& [want, by] = it->second;
            if (type == want) {
                continue;
            }
            const std::string first = by
                ? std::string(TF_OperationName(by)) + " is " + TypeName(want)
                : attr + " is " + TypeName(want) + " (--attr)";
            // A Const is the one to change: its type is guessed from its
            // value, where a placeholder says the type of what it is fed.
            const bool first_const = by && std::string(TF_OperationOpType(by)) == "Const" &&
                std::string(TF_OperationOpType(op)) != "Const";
            std::string message = node.name() + ": inputs disagree on " + attr;
            message += ": " + first;
            message += ", " + input;
            message += " is " + TypeName(type);
            message += "\n" + (first_const ? TypeHint(by, type) : TypeHint(op, want));
            throw inner::tf::Error(message);
        }
    }
}

// Adds `node` to `graph` with TF_NewOperation and returns it as TensorFlow
// keeps it. Throws tf::Error.
tensorflow::NodeDef Add(TF_Graph* graph, const tensorflow::NodeDef& node, const Real& real = {}) {
    // Every check of ours comes before TF_NewOperation: a description is freed
    // only by TF_FinishOperation, which may add the node.
    inner::tf::Status status;
    Buffer buffer = NewBuffer();
    TF_GraphGetOpDef(graph, node.op().c_str(), buffer.get(), status.get());
    status.Check(node.name());
    tensorflow::OpDef def;
    def.ParseFromArray(buffer->data, static_cast<int>(buffer->length));

    for (const auto& [name, value] : node.attr()) {
        bool known = name.starts_with('_'); // internal, such as _class
        for (const tensorflow::OpDef::AttrDef& attr : def.attr()) {
            known = known || attr.name() == name;
        }
        if (!known) {
            throw inner::tf::Error(node.name() + ": " + node.op() + " has no attribute " + name);
        }
    }
    std::vector<std::string> data;
    std::vector<TF_Operation*> control;
    for (const std::string& input : node.input()) {
        if (input.starts_with('^')) {
            TF_Operation* op = TF_GraphOperationByName(graph, input.c_str() + 1);
            if (!op) {
                throw inner::tf::Error(node.name() + ": no node " + input.substr(1));
            }
            control.push_back(op);
        } else {
            data.push_back(input);
        }
    }
    const std::vector<int> sizes = ArgumentSizes(def, node, static_cast<int>(data.size()));
    std::vector<std::vector<TF_Output>> arguments;
    arguments.reserve(sizes.size());
    size_t next = 0;
    for (const int size : sizes) {
        std::vector<TF_Output> outputs;
        outputs.reserve(static_cast<size_t>(size));
        for (int k = 0; k < size; ++k) {
            outputs.push_back(Output(graph, node.name(), data[next++]));
        }
        arguments.push_back(std::move(outputs));
    }

    CheckTypes(def, node, arguments, real);

    TF_OperationDescription* description =
        TF_NewOperation(graph, node.op().c_str(), node.name().c_str());
    for (int i = 0; i < def.input_arg_size(); ++i) {
        const tensorflow::OpDef::ArgDef& arg = def.input_arg(i);
        if (!arg.number_attr().empty() || !arg.type_list_attr().empty()) {
            TF_AddInputList(
                description,
                arguments[i].data(),
                static_cast<int>(arguments[i].size())
            );
        } else {
            TF_AddInput(description, arguments[i][0]);
        }
    }
    for (TF_Operation* op : control) {
        TF_AddControlInput(description, op);
    }
    std::string attr_error;
    for (const auto& [name, value] : node.attr()) {
        const std::string bytes = value.SerializeAsString();
        TF_SetAttrValueProto(description, name.c_str(), bytes.data(), bytes.size(), status.get());
        if (TF_GetCode(status.get()) != TF_OK && attr_error.empty()) {
            attr_error = name + ": " + TF_Message(status.get());
        }
    }
    if (!node.device().empty()) {
        TF_SetDevice(description, node.device().c_str());
    }
    TF_FinishOperation(description, status.get());
    status.Check(node.name());
    if (!attr_error.empty()) {
        // TensorFlow may have taken the node without the attribute: Has() tells.
        throw inner::tf::Error(node.name() + ": " + attr_error);
    }
    return CanonicalOf(graph, node.name());
}

} // namespace

Checked::Checked(const tensorflow::GraphDef& def)
    : graph_(TF_NewGraph()) {
    try {
        const std::string bytes = def.SerializeAsString();
        const Buffer buffer(TF_NewBufferFromString(bytes.data(), bytes.size()), TF_DeleteBuffer);
        const std::unique_ptr<TF_ImportGraphDefOptions, decltype(&TF_DeleteImportGraphDefOptions)>
            options(TF_NewImportGraphDefOptions(), TF_DeleteImportGraphDefOptions);
        inner::tf::Status status;
        TF_GraphImportGraphDef(graph_, buffer.get(), options.get(), status.get());
        status.Check("graph");
    } catch (...) {
        TF_DeleteGraph(graph_);
        throw;
    }
}

Checked::~Checked() {
    TF_DeleteGraph(graph_);
}

tensorflow::NodeDef Checked::Extend(const tensorflow::NodeDef& node) {
    return Add(graph_, node);
}

tensorflow::NodeDef Checked::Complete(const tensorflow::NodeDef& node) const {
    const std::unique_ptr<TF_Graph, decltype(&TF_DeleteGraph)> scratch(
        TF_NewGraph(),
        TF_DeleteGraph
    );
    inner::tf::Status status;
    // The functions of the graph too: a node that calls one has it as its op,
    // which the scratch graph would not know otherwise.
    const int count = TF_GraphNumFunctions(graph_);
    std::vector<TF_Function*> functions(static_cast<size_t>(count), nullptr);
    const int got = TF_GraphGetFunctions(graph_, functions.data(), count, status.get());
    std::vector<std::unique_ptr<TF_Function, decltype(&TF_DeleteFunction)>> owned;
    owned.reserve(static_cast<size_t>(std::max(got, 0)));
    for (int i = 0; i < got; ++i) {
        owned.emplace_back(functions[static_cast<size_t>(i)], TF_DeleteFunction);
    }
    status.Check(node.name() + ": the functions of the graph");
    for (const auto& function : owned) {
        TF_GraphCopyFunction(scratch.get(), function.get(), nullptr, status.get());
        status.Check(node.name() + ": the function " + TF_FunctionName(function.get()));
    }
    tensorflow::NodeDef copy = node;
    Real real;
    copy.clear_input();
    int k = 0;
    for (const std::string& input : node.input()) {
        if (input.starts_with('^')) {
            continue; // nothing is inferred from a control input
        }
        const TF_Output output = Output(graph_, node.name(), input);
        const int rank = TF_GraphGetTensorNumDims(graph_, output, status.get()); // -1: unknown
        std::vector<int64_t> dims(std::max(rank, 0));
        if (rank > 0) {
            TF_GraphGetTensorShape(graph_, output, dims.data(), rank, status.get());
        }
        const std::string name = "input" + std::to_string(k++);
        TF_OperationDescription* placeholder =
            TF_NewOperation(scratch.get(), "Placeholder", name.c_str());
        TF_SetAttrType(placeholder, "dtype", TF_OperationOutputType(output));
        TF_SetAttrShape(placeholder, "shape", dims.data(), rank);
        TF_Operation* made = TF_FinishOperation(placeholder, status.get());
        status.Check(node.name() + ": the input " + input);
        real[made] = output.oper;
        copy.add_input(name);
    }
    tensorflow::NodeDef completed = Add(scratch.get(), copy, real);
    completed.clear_input();
    for (const std::string& input : node.input()) {
        completed.add_input(input);
    }
    completed.set_device(node.device());
    return completed;
}

bool Checked::Has(const std::string& name) const {
    return TF_GraphOperationByName(graph_, name.c_str()) != nullptr;
}

tensorflow::NodeDef Checked::Canonical(const std::string& name) const {
    return CanonicalOf(graph_, name);
}

std::vector<tensorflow::DataType> Checked::InputTypes(const std::string& name) const {
    std::vector<tensorflow::DataType> types;
    if (TF_Operation* op = TF_GraphOperationByName(graph_, name.c_str())) {
        for (int i = 0; i < TF_OperationNumInputs(op); ++i) {
            types.push_back(static_cast<tensorflow::DataType>(TF_OperationInputType({op, i})));
        }
    }
    return types;
}

std::vector<tensorflow::DataType> Checked::OutputTypes(const std::string& name) const {
    std::vector<tensorflow::DataType> types;
    if (TF_Operation* op = TF_GraphOperationByName(graph_, name.c_str())) {
        for (int i = 0; i < TF_OperationNumOutputs(op); ++i) {
            types.push_back(static_cast<tensorflow::DataType>(TF_OperationOutputType({op, i})));
        }
    }
    return types;
}

bool IsOp(const std::string& name) {
    TF_Graph* graph = TF_NewGraph();
    inner::tf::Status status;
    const Buffer buffer(TF_NewBuffer(), TF_DeleteBuffer);
    TF_GraphGetOpDef(graph, name.c_str(), buffer.get(), status.get());
    TF_DeleteGraph(graph);
    return TF_GetCode(status.get()) == TF_OK;
}

void CheckFunction(const tensorflow::GraphDef& def, const std::string& name) {
    const tensorflow::FunctionDef* function = nullptr;
    for (const tensorflow::FunctionDef& f : def.library().function()) {
        if (f.signature().name() == name) {
            function = &f;
        }
    }
    if (!function) {
        return;
    }
    for (const auto& attr : function->signature().attr()) {
        if (!attr.has_default_value()) {
            return; // its call needs a value of it: checked by its calls
        }
    }
    // Only the library: the nodes of the graph are checked apart, and a
    // function is checked where it is called, so this one alone.
    tensorflow::GraphDef scratch;
    *scratch.mutable_library() = def.library();
    *scratch.mutable_versions() = def.versions();
    tensorflow::NodeDef call;
    call.set_name("empiric_check/" + name);
    call.set_op(name);
    for (const auto& arg : function->signature().input_arg()) {
        const tensorflow::DataType type = arg.type();
        if (!arg.type_attr().empty() || !arg.type_list_attr().empty() ||
            !arg.number_attr().empty() || type == tensorflow::DT_RESOURCE ||
            type == tensorflow::DT_VARIANT || type == tensorflow::DT_INVALID) {
            return;
        }
        tensorflow::NodeDef* placeholder = scratch.add_node();
        placeholder->set_name("empiric_check/" + arg.name());
        placeholder->set_op("Placeholder");
        (*placeholder->mutable_attr())["dtype"].set_type(type);
        call.add_input(placeholder->name());
    }
    *scratch.add_node() = call;
    try {
        const Checked checked(scratch);
    } catch (const inner::tf::Error& error) {
        throw inner::tf::Error("function " + name + ": " + error.what());
    }
}

tensorflow::NodeDef CheckPut(
    const tensorflow::GraphDef& def,
    const tensorflow::NodeDef& node,
    const std::string& function
) {
    tensorflow::GraphDef next = def;
    const inner::definition::Validator validator;
    const inner::definition::NodeEditor editor(validator);
    editor.Put(next, node, function); // the structure first: names, inputs of nodes that exist
    if (!function.empty()) {
        const Checked checked(next);
        CheckFunction(next, function);
        return node;
    }
    Checked checked(def);
    if (!checked.Has(node.name())) {
        return checked.Extend(node);
    }
    editor.Put(next, checked.Complete(node));
    return Checked(next).Canonical(node.name());
}

} // namespace empiric::definition
