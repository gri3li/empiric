#include "runtime/runtime.h"

#include <algorithm>
#include <charconv>
#include <memory>
#include <utility>
#include <vector>

#include "tensorflow/core/framework/op_def.pb.h"
#include "tf/status.h"

namespace tfvfs::runtime {
namespace {

using Buffer = std::unique_ptr<TF_Buffer, decltype(&TF_DeleteBuffer)>;

Buffer NewBuffer() {
    return Buffer(TF_NewBuffer(), TF_DeleteBuffer);
}

std::string InputNode(const std::string& input) {
    return input.substr(0, input.find(':'));
}

// The output of `input`, "x" or "x:1"; throws when there is no node x or the
// number is not one.
TF_Output Output(TF_Graph* graph, const std::string& node_name, const std::string& input) {
    TF_Operation* op = TF_GraphOperationByName(graph, InputNode(input).c_str());
    if (!op) {
        throw tf::Error(node_name + ": no node " + InputNode(input));
    }
    const size_t colon = input.find(':');
    if (colon == std::string::npos) {
        return {op, 0};
    }
    int index = 0;
    const char* end = input.data() + input.size();
    const auto [rest, error] = std::from_chars(input.data() + colon + 1, end, index);
    if (error != std::errc() || rest != end || index < 0) {
        throw tf::Error(node_name + ": a bad input " + input);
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
            throw tf::Error(node.name() + ": two lists of inputs without their sizes: set " + attr);
        }
    }
    if (unknown >= 0) {
        sizes[unknown] = inputs - known;
        known = inputs;
    }
    if (known != inputs || (unknown >= 0 && sizes[unknown] < 0)) {
        throw tf::Error(
            node.name() + ": " + node.op() + " takes " + std::to_string(known) +
            " inputs, the node has " + std::to_string(inputs)
        );
    }
    return sizes;
}

tensorflow::NodeDef CanonicalOf(TF_Graph* graph, const std::string& name) {
    TF_Operation* op = TF_GraphOperationByName(graph, name.c_str());
    if (!op) {
        throw tf::Error("no node " + name);
    }
    tf::Status status;
    Buffer buffer = NewBuffer();
    TF_OperationToNodeDef(op, buffer.get(), status.get());
    status.Check(name);
    tensorflow::NodeDef node;
    node.ParseFromArray(buffer->data, static_cast<int>(buffer->length));
    return node;
}

// Adds `node` to `graph` with TF_NewOperation and returns it as TensorFlow
// keeps it. Throws tf::Error.
tensorflow::NodeDef Add(TF_Graph* graph, const tensorflow::NodeDef& node) {
    // Every check of ours comes before TF_NewOperation: a description is freed
    // only by TF_FinishOperation, which may add the node.
    tf::Status status;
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
            throw tf::Error(node.name() + ": " + node.op() + " has no attribute " + name);
        }
    }
    std::vector<std::string> data;
    std::vector<TF_Operation*> control;
    for (const std::string& input : node.input()) {
        if (input.starts_with('^')) {
            TF_Operation* op = TF_GraphOperationByName(graph, input.c_str() + 1);
            if (!op) {
                throw tf::Error(node.name() + ": no node " + input.substr(1));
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
        throw tf::Error(node.name() + ": " + attr_error);
    }
    return CanonicalOf(graph, node.name());
}

} // namespace

Runtime::Runtime(const tensorflow::GraphDef& def, const std::string& target)
    : graph_(TF_NewGraph()) {
    try {
        const std::string bytes = def.SerializeAsString();
        const Buffer buffer(TF_NewBufferFromString(bytes.data(), bytes.size()), TF_DeleteBuffer);
        const std::unique_ptr<TF_ImportGraphDefOptions, decltype(&TF_DeleteImportGraphDefOptions)>
            options(TF_NewImportGraphDefOptions(), TF_DeleteImportGraphDefOptions);
        tf::Status status;
        TF_GraphImportGraphDef(graph_, buffer.get(), options.get(), status.get());
        status.Check("graph");

        const std::unique_ptr<TF_SessionOptions, decltype(&TF_DeleteSessionOptions)> session(
            TF_NewSessionOptions(),
            TF_DeleteSessionOptions
        );
        if (!target.empty()) {
            TF_SetTarget(session.get(), target.c_str());
        }
        session_ = TF_NewSession(graph_, session.get(), status.get());
        status.Check("session");
    } catch (...) {
        TF_DeleteGraph(graph_);
        throw;
    }
}

Runtime::~Runtime() {
    tf::Status status;
    TF_CloseSession(session_, status.get());
    TF_DeleteSession(session_, status.get());
    TF_DeleteGraph(graph_);
}

tensorflow::NodeDef Runtime::Extend(const tensorflow::NodeDef& node) {
    return Add(graph_, node);
}

tensorflow::NodeDef Runtime::Complete(const tensorflow::NodeDef& node) const {
    const std::unique_ptr<TF_Graph, decltype(&TF_DeleteGraph)> scratch(
        TF_NewGraph(),
        TF_DeleteGraph
    );
    tf::Status status;
    tensorflow::NodeDef copy = node;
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
        TF_FinishOperation(placeholder, status.get());
        status.Check(node.name() + ": the input " + input);
        copy.add_input(name);
    }
    tensorflow::NodeDef completed = Add(scratch.get(), copy);
    completed.clear_input();
    for (const std::string& input : node.input()) {
        completed.add_input(input);
    }
    completed.set_device(node.device());
    return completed;
}

bool Runtime::Has(const std::string& name) const {
    return TF_GraphOperationByName(graph_, name.c_str()) != nullptr;
}

tensorflow::NodeDef Runtime::Canonical(const std::string& name) const {
    return CanonicalOf(graph_, name);
}

} // namespace tfvfs::runtime
