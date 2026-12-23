#include "probe/probe.h"

#include <algorithm>
#include <charconv>
#include <cmath>
#include <cstdint>
#include <functional>
#include <limits>
#include <set>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

#include "inner/tf/status.h"
#include "tensorflow/core/framework/types.h"

namespace empiric::probe {
namespace {

// TensorDebugModes of TensorFlow, and numerics.
constexpr int kCurtHealth = 2;
constexpr int kConciseHealth = 3;
constexpr int kFullHealth = 4;
constexpr int kShape = 5;
constexpr int kNumericsValue = 6;

// The size of the sum of SHAPE: id, dtype, rank, size, six dimensions.
constexpr int kShapeSize = 10;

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

TF_Operation* Finish(TF_OperationDescription* description, const std::string& name) {
    inner::tf::Status status;
    TF_Operation* op = TF_FinishOperation(description, status.get());
    status.Check(name);
    return op;
}

// The ops of the probe numerics, each named <prefix>/<name>.
class Builder {
public:
    Builder(TF_Graph* graph, std::string prefix)
        : graph_(graph)
        , prefix_(std::move(prefix)) {}

    // An op of `inputs`, its attributes set by `set`; its output 0.
    TF_Output
    Op(const char* type,
       const char* name,
       const std::vector<TF_Output>& inputs,
       const std::function<void(TF_OperationDescription*)>& set = {}) const {
        const std::string full = prefix_ + "/" + name;
        TF_OperationDescription* description = TF_NewOperation(graph_, type, full.c_str());
        for (const TF_Output input : inputs) {
            TF_AddInput(description, input);
        }
        if (set) {
            set(description);
        }
        return {Finish(description, full), 0};
    }

    // An op of a list of `inputs`, as Pack and ConcatV2 take them, then
    // `rest`.
    TF_Output ListOp(
        const char* type,
        const char* name,
        const std::vector<TF_Output>& inputs,
        const std::vector<TF_Output>& rest = {}
    ) const {
        const std::string full = prefix_ + "/" + name;
        TF_OperationDescription* description = TF_NewOperation(graph_, type, full.c_str());
        TF_AddInputList(description, inputs.data(), static_cast<int>(inputs.size()));
        for (const TF_Output input : rest) {
            TF_AddInput(description, input);
        }
        return {Finish(description, full), 0};
    }

    // A Const of `type` and `dims`, all of whose one element is `value`: a
    // scalar when `dims` is empty, or {1}.
    template <typename T>
    TF_Output
    Const(const char* name, TF_DataType type, const std::vector<int64_t>& dims, T value) const {
        TF_Tensor* tensor =
            TF_AllocateTensor(type, dims.data(), static_cast<int>(dims.size()), sizeof(T));
        *static_cast<T*>(TF_TensorData(tensor)) = value;
        return Op("Const", name, {}, [tensor, type](TF_OperationDescription* description) {
            inner::tf::Status status;
            TF_SetAttrTensor(description, "value", tensor, status.get());
            TF_DeleteTensor(tensor);
            status.Check("Const");
            TF_SetAttrType(description, "dtype", type);
        });
    }

    TF_Output Cast(const char* name, TF_Output input) const {
        return Op("Cast", name, {input}, [](TF_OperationDescription* description) {
            TF_SetAttrType(description, "DstT", TF_DOUBLE);
        });
    }

private:
    TF_Graph* graph_;
    std::string prefix_;
};

// The probe numerics after `output`: the sum of SHAPE, then the least, the
// greatest and the mean of its values but NaN, and its counts of NaN and of
// Inf, as doubles.
TF_Output Numerics(TF_Graph* graph, TF_Output output, int id, const std::string& name) {
    const Builder b(graph, name);
    const TF_Output shape =
        b.Op("DebugNumericSummaryV2", "shape", {output}, [id](TF_OperationDescription* d) {
            TF_SetAttrType(d, "output_dtype", TF_DOUBLE);
            TF_SetAttrInt(d, "tensor_debug_mode", kShape);
            TF_SetAttrInt(d, "tensor_id", id);
        });
    const TF_Output axis = b.Const<int32_t>("axis", TF_INT32, {}, 0);
    const TF_Output all = b.Const<int32_t>("all", TF_INT32, {1}, -1);
    const TF_Output flat = b.Op("Reshape", "flat", {b.Cast("double", output), all});
    const TF_Output nan = b.Op("IsNan", "is_nan", {flat});
    const auto sum = [&](const char* label, TF_Output input) {
        return b.Op("Sum", label, {input, axis});
    };
    const double inf = std::numeric_limits<double>::infinity();
    const TF_Output least =
        b.Op("SelectV2", "but_nan_least", {nan, b.Const<double>("inf", TF_DOUBLE, {}, inf), flat});
    const TF_Output greatest = b.Op(
        "SelectV2",
        "but_nan_greatest",
        {nan, b.Const<double>("minus_inf", TF_DOUBLE, {}, -inf), flat}
    );
    const TF_Output values =
        b.Op("SelectV2", "but_nan", {nan, b.Const<double>("zero", TF_DOUBLE, {}, 0.0), flat});
    const TF_Output nans = sum("nans", b.Cast("nan_count", nan));
    const TF_Output counted =
        b.Op("Sub", "counted", {b.Cast("size", b.Op("Size", "size_int", {flat})), nans});
    const TF_Output stats = b.ListOp(
        "Pack",
        "stats",
        {b.Op("Min", "min", {least, axis}),
         b.Op("Max", "max", {greatest, axis}),
         b.Op("RealDiv", "mean", {sum("total", values), counted}),
         nans,
         sum("infs", b.Cast("inf_count", b.Op("IsInf", "is_inf", {flat})))}
    );
    return b.ListOp("ConcatV2", "sum", {shape, stats}, {axis});
}

// A number of a sum as text: a count as an integer, 5; another as the
// shortest text that reads back as it, 0.25.
std::string Number(double value) {
    if (std::isnan(value)) {
        return "nan";
    }
    if (std::isinf(value)) {
        return value > 0 ? "inf" : "-inf";
    }
    char text[64];
    const std::to_chars_result result = std::to_chars(text, text + sizeof(text), value);
    return std::string(text, result.ptr);
}

std::string TypeName(double value) {
    return tensorflow::DataTypeString(static_cast<tensorflow::DataType>(static_cast<int>(value)));
}

// The shape in `sum`, laid out as the sum of SHAPE: as a tensor is shown,
// [2 3]; its last six dimensions after "…" for more.
std::string ShapeText(const double* sum) {
    const int rank = static_cast<int>(sum[2]);
    std::string text = "[";
    if (rank > 6) {
        text += "…";
    }
    const int shown = std::min(rank, 6);
    for (int d = 0; d < shown; ++d) {
        text += text.size() > 1 ? " " : "";
        text += Number(sum[4 + d]);
    }
    return text + "]";
}

} // namespace

const std::vector<Mode> kModes = {
    {"no-tensor", kNoTensor},
    {"curt-health", kCurtHealth},
    {"concise-health", kConciseHealth},
    {"full-health", kFullHealth},
    {"shape", kShape},
};

const Mode kNumerics = {"numerics", kNumericsValue};

int ModeOf(const std::string& name, const std::vector<Mode>& modes) {
    std::string names;
    for (const Mode& mode : modes) {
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
    if (mode == kShape || mode == kNumericsValue) {
        return Numeric(type);
    }
    return Floating(type);
}

TF_Output Add(TF_Graph* graph, TF_Output output, int mode, int id, const std::string& name) {
    if (mode == kNoTensor) {
        return output;
    }
    if (mode == kNumericsValue) {
        return Numerics(graph, output, id, name);
    }
    TF_OperationDescription* description =
        TF_NewOperation(graph, "DebugNumericSummaryV2", name.c_str());
    TF_AddInput(description, output);
    TF_SetAttrType(description, "output_dtype", TF_DOUBLE);
    TF_SetAttrInt(description, "tensor_debug_mode", mode);
    TF_SetAttrInt(description, "tensor_id", id);
    return {Finish(description, name), 0};
}

std::vector<Field> Decode(int mode, const TF_Tensor* sum) {
    const auto size = static_cast<int>(TF_TensorElementCount(sum));
    const auto* v = static_cast<const double*>(TF_TensorData(sum));
    const auto need = [size](int count) {
        if (size != count) {
            throw std::invalid_argument(
                "a sum of " + std::to_string(size) + " values, not " + std::to_string(count)
            );
        }
    };
    if (TF_TensorType(sum) != TF_DOUBLE) {
        throw std::invalid_argument("a sum not of doubles");
    }
    switch (mode) {
        case kCurtHealth:
            need(2);
            return {{"inf or nan", v[1] != 0 ? "yes" : "no"}};
        case kConciseHealth:
            need(5);
            return {
                {"size", Number(v[1])},
                {"-inf", Number(v[2])},
                {"+inf", Number(v[3])},
                {"nan", Number(v[4])}
            };
        case kFullHealth:
            need(11);
            return {
                {"type", TypeName(v[2])},
                {"rank", Number(v[3])},
                {"size", Number(v[4])},
                {"-inf", Number(v[5])},
                {"+inf", Number(v[6])},
                {"nan", Number(v[7])},
                {"negative", Number(v[8])},
                {"zero", Number(v[9])},
                {"positive", Number(v[10])}
            };
        case kShape:
            need(kShapeSize);
            return {{"type", TypeName(v[1])}, {"shape", ShapeText(v)}, {"size", Number(v[3])}};
        case kNumericsValue: {
            need(kShapeSize + 5);
            const double* stats = v + kShapeSize;
            // No value but NaN: no least, greatest nor mean.
            const bool none = v[3] - stats[3] <= 0;
            const auto value = [none](double x) {
                return none ? std::string("-") : Number(x);
            };
            return {
                {"type", TypeName(v[1])},
                {"shape", ShapeText(v)},
                {"size", Number(v[3])},
                {"min", value(stats[0])},
                {"max", value(stats[1])},
                {"mean", value(stats[2])},
                {"nan", Number(stats[3])},
                {"inf", Number(stats[4])}
            };
        }
        default:
            throw std::invalid_argument("no sum to decode of the mode " + std::to_string(mode));
    }
}

} // namespace empiric::probe
