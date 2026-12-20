#include "probe/probe.h"

#include <set>
#include <stdexcept>
#include <string>

#include "tf/status.h"

namespace empiric::probe {
namespace {

// TensorDebugMode of SHAPE.
constexpr int kShape = 5;

bool Floating(TF_DataType type) {
    return type == TF_HALF || type == TF_BFLOAT16 || type == TF_FLOAT || type == TF_DOUBLE;
}

bool Numeric(TF_DataType type) {
    switch (type) {
        case TF_INT8:
        case TF_INT16:
        case TF_INT32:
        case TF_INT64:
        case TF_UINT8:
        case TF_UINT16:
        case TF_UINT32:
        case TF_UINT64:
        case TF_BOOL:
            return true;
        default:
            return Floating(type);
    }
}

bool ControlFlow(const std::string& op) {
    static const std::set<std::string> ops = {
        "Switch",
        "RefSwitch",
        "Merge",
        "RefMerge",
        "Enter",
        "RefEnter",
        "Exit",
        "RefExit",
        "NextIteration",
        "RefNextIteration",
        "LoopCond",
    };
    return ops.contains(op);
}

} // namespace

const std::vector<Mode> kModes = {
    {"no-tensor", kNoTensor},
    {"curt-health", 2},
    {"concise-health", 3},
    {"full-health", 4},
    {"shape", kShape},
};

int ModeOf(const std::string& name) {
    std::string names;
    for (const Mode& mode : kModes) {
        if (name == mode.name) {
            return mode.value;
        }
        names += std::string(names.empty() ? "" : ", ") + mode.name;
    }
    throw std::invalid_argument(name + ": not a mode, such as " + names);
}

bool Takes(int mode, TF_Output output) {
    if (ControlFlow(TF_OperationOpType(output.oper))) {
        return false;
    }
    const TF_DataType type = TF_OperationOutputType(output);
    if (type >= 100 || type == TF_RESOURCE || type == TF_VARIANT) {
        return false; // a reference, or no tensor of values
    }
    if (mode == kNoTensor) {
        return true;
    }
    if (mode == kShape) {
        return Numeric(type);
    }
    return Floating(type);
}

TF_Output Add(TF_Graph* graph, TF_Output output, int mode, int id, const std::string& name) {
    if (mode == kNoTensor) {
        return output;
    }
    TF_OperationDescription* description =
        TF_NewOperation(graph, "DebugNumericSummaryV2", name.c_str());
    TF_AddInput(description, output);
    TF_SetAttrType(description, "output_dtype", TF_DOUBLE);
    TF_SetAttrInt(description, "tensor_debug_mode", mode);
    TF_SetAttrInt(description, "tensor_id", id);
    tf::Status status;
    TF_Operation* op = TF_FinishOperation(description, status.get());
    status.Check(name);
    return {op, 0};
}

} // namespace empiric::probe
