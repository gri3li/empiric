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
//
// For tfdbg/, which writes them for Debugger V2 of TensorBoard (--debug).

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

// The TensorDebugMode of NO_TENSOR: no probe.
inline constexpr int kNoTensor = 1;

// The TensorDebugMode of the mode `name`. Throws std::invalid_argument that
// names the modes.
int ModeOf(const std::string& name);

// Whether `mode` takes `output`, as tfdbg of Python does: the health modes
// floats, shape numbers and bool, no-tensor all. Never a reference, a
// resource or a variant, nor an output of an op of control flow, such as
// Switch or Enter: a probe after one could be in a frame of a loop.
bool Takes(int mode, TF_Output output);

// Adds the probe of `mode` after `output`, named `name`, with `id` as its
// tensor_id, and returns its output: a vector of doubles, as the mode lays
// it out. For no-tensor, `output` itself. Throws tf::Error.
TF_Output Add(TF_Graph* graph, TF_Output output, int mode, int id, const std::string& name);

} // namespace empiric::probe
