// Probes: ops added to the graph of a run, after an output, that sum a tensor
// up on the server, so that the client gets a few numbers instead of the
// tensor. They are DebugNumericSummaryV2 of TensorFlow, by its modes:
//
//   no-tensor        no probe: the output itself
//   curt-health      whether it has an Inf or a NaN
//   concise-health   its size and its counts of -Inf, +Inf and NaN
//   full-health      its type, rank and size, and the counts of -Inf, +Inf,
//                    NaN, the negative, the zero and the positive
//   shape            its type, rank, size and shape
//   numerics         ours, as shape, then the least, the greatest and the mean
//                    of its values but NaN, and its counts of NaN and of Inf
//
// For tfdbg/, which writes them for Debugger V2 of TensorBoard (--debug), and
// for a client that reads them, by Decode().

#pragma once

#include <string>
#include <vector>

#include "tensorflow/c/c_api.h"

namespace empiric::probe {

// A mode and its TensorDebugMode of TensorFlow
// (tensorflow/core/protobuf/debug_event.proto).
struct Mode {
    const char* name;
    int value;
};

// The modes of DebugNumericSummaryV2. FULL_NUMERICS is not one: the kernel
// does not do it ("Unimplemented tensor debug mode: 6"). FULL_TENSOR neither:
// it is the tensor itself, not a sum of it.
extern const std::vector<Mode> kModes;

// numerics: what FULL_NUMERICS would be, of other ops, as the kernel does not
// do it; so of a client only, as Debugger V2 knows it not. Its value is the
// one of FULL_NUMERICS, 6.
extern const Mode kNumerics;

// The TensorDebugMode of NO_TENSOR: no probe.
inline constexpr int kNoTensor = 1;

// The value of the mode `name` of `modes`. Throws std::invalid_argument that
// names them.
int ModeOf(const std::string& name, const std::vector<Mode>& modes);

// Whether `mode` takes `output`, as tfdbg of Python does: the health modes
// floats, shape and numerics numbers and bool, no-tensor all. Never a reference, a
// resource or a variant, nor an output of an op of control flow, such as
// Switch or Enter: a probe after one could be in a frame of a loop.
bool Takes(int mode, TF_Output output);

// Adds the probe of `mode` after `output`, named `name`, with `id` as its
// tensor_id, and returns its output: a vector of doubles, as the mode lays
// it out. For no-tensor, `output` itself. Throws tf::Error.
TF_Output Add(TF_Graph* graph, TF_Output output, int mode, int id, const std::string& name);

// A part of a sum, named: "size" and "5", "min" and "0.25".
struct Field {
    std::string name;
    std::string value;
};

// The fields of `sum`, the output of the probe of `mode`, in the order it
// lays them out:
//
//   curt-health      inf or nan (yes or no)
//   concise-health   size, -inf, +inf, nan
//   full-health      type, rank, size, -inf, +inf, nan, negative, zero, positive
//   shape            type, shape, size
//   numerics         type, shape, size, min, max, mean, nan, inf
//
// negative, zero and positive count the finite values: an Inf is in -inf or
// +inf. A shape is as a tensor is shown, [2 3], [] for a scalar, its last six
// dimensions after "…" for more. min, max and mean are "-" when there is no
// value but NaN. Throws std::invalid_argument for no-tensor, another mode, or
// a sum of another size.
std::vector<Field> Decode(int mode, const TF_Tensor* sum);

} // namespace empiric::probe
