#include "inner/probe/builder.h"

#include <limits>
#include <set>
#include <utility>

#include "inner/probe/mode.h"
#include "inner/tf/status.h"

namespace empiric::inner::probe {

    class Builder::Ops {
      public:
        Ops(TF_Graph* graph, std::string prefix)
            : graph_(graph)
            , prefix_(std::move(prefix)) {}

        // An op of `inputs`, its attributes set by `set`; its output 0.
        TF_Output Op(
            const char* type,
            const char* name,
            const std::vector<TF_Output>& inputs,
            const std::function<void(TF_OperationDescription*)>& set = {}
        ) const {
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
        TF_Output Const(
            const char* name,
            TF_DataType type,
            const std::vector<int64_t>& dims,
            T value
        ) const {
            TF_Tensor* tensor =
                TF_AllocateTensor(type, dims.data(), static_cast<int>(dims.size()), sizeof(T));
            *static_cast<T*>(TF_TensorData(tensor)) = value;

            return Op("Const", name, {}, [tensor, type](TF_OperationDescription* description) {
                tf::Status status;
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

    bool Builder::Takes(int mode, TF_Output output) const {
        if (ControlFlow(TF_OperationOpType(output.oper))) {
            return false;
        }
        const TF_DataType type = TF_OperationOutputType(output);
        if (type >= 100 || type == TF_RESOURCE || type == TF_VARIANT) {
            return false; // a reference, or no tensor of values
        }
        if (mode == Mode::kNoTensor) {
            return true;
        }
        if (mode == Mode::kShape || mode == Mode::kNumericsValue) {
            return Numeric(type);
        }

        return Floating(type);
    }

    TF_Output Builder::Add(
        TF_Graph* graph,
        TF_Output output,
        int mode,
        int id,
        const std::string& name
    ) const {
        if (mode == Mode::kNoTensor) {
            return output;
        }
        if (mode == Mode::kNumericsValue) {
            return Numerics(graph, output, id, name);
        }
        TF_OperationDescription* description = TF_NewOperation(
            graph,
            "DebugNumericSummaryV2",
            name.c_str()
        );
        TF_AddInput(description, output);
        TF_SetAttrType(description, "output_dtype", TF_DOUBLE);
        TF_SetAttrInt(description, "tensor_debug_mode", mode);
        TF_SetAttrInt(description, "tensor_id", id);

        return {Finish(description, name), 0};
    }

    TF_Output Builder::Numerics(
        TF_Graph* graph,
        TF_Output output,
        int id,
        const std::string& name
    ) {
        const Ops b(graph, name);
        const TF_Output shape =
            b.Op("DebugNumericSummaryV2", "shape", {output}, [id](TF_OperationDescription* d) {
                TF_SetAttrType(d, "output_dtype", TF_DOUBLE);
                TF_SetAttrInt(d, "tensor_debug_mode", Mode::kShape);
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
        const TF_Output least = b.Op(
            "SelectV2",
            "but_nan_least",
            {nan, b.Const<double>("inf", TF_DOUBLE, {}, inf), flat}
        );
        const TF_Output greatest = b.Op(
            "SelectV2",
            "but_nan_greatest",
            {nan, b.Const<double>("minus_inf", TF_DOUBLE, {}, -inf), flat}
        );
        const TF_Output values = b.Op(
            "SelectV2",
            "but_nan",
            {nan, b.Const<double>("zero", TF_DOUBLE, {}, 0.0), flat}
        );
        const TF_Output nans = sum("nans", b.Cast("nan_count", nan));
        const TF_Output counted = b.Op(
            "Sub",
            "counted",
            {b.Cast("size", b.Op("Size", "size_int", {flat})), nans}
        );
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

    bool Builder::Floating(TF_DataType type) {
        return type == TF_HALF || type == TF_BFLOAT16 || type == TF_FLOAT || type == TF_DOUBLE;
    }

    bool Builder::Numeric(TF_DataType type) {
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

    bool Builder::ControlFlow(const std::string& op) {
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

    TF_Operation* Builder::Finish(TF_OperationDescription* description, const std::string& name) {
        tf::Status status;
        TF_Operation* op = TF_FinishOperation(description, status.get());
        status.Check(name);

        return op;
    }

}
