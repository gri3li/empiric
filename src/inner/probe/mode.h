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
// For node run, which writes them for Debugger V2 of TensorBoard (--debug), and
// for a client that reads them, by Converter.

#pragma once

#include <string>
#include <vector>

namespace empiric::inner::probe {

    // A mode and its TensorDebugMode of TensorFlow
    // (tensorflow/core/protobuf/debug_event.proto).
    struct Mode {
        // NO_TENSOR: no probe.
        static constexpr int kNoTensor = 1;
        static constexpr int kCurtHealth = 2;
        static constexpr int kConciseHealth = 3;
        static constexpr int kFullHealth = 4;
        static constexpr int kShape = 5;
        // The value of numerics, the one of FULL_NUMERICS.
        static constexpr int kNumericsValue = 6;

        // The modes of DebugNumericSummaryV2. FULL_NUMERICS is not one: the kernel
        // does not do it ("Unimplemented tensor debug mode: 6"). FULL_TENSOR
        // neither: it is the tensor itself, not a sum of it.
        static const std::vector<Mode> kModes;

        // numerics: what FULL_NUMERICS would be, of other ops; so of a client only,
        // as Debugger V2 knows it not. TensorFlow's Min and Max give NaN for a
        // tensor with a NaN, which would hide the rest.
        static const Mode kNumerics;

        // The value of the mode `name` of `modes`. Throws std::invalid_argument
        // that names them.
        static int ValueOf(const std::string& name, const std::vector<Mode>& modes);

        const char* name;
        int value;
    };

}
