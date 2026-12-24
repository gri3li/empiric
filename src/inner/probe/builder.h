// Adds probes to a graph of the C API; the graph of the definition does not
// change.

#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "tensorflow/c/c_api.h"

namespace empiric::inner::probe {

    class Builder {
      public:
        // Whether `mode` takes `output`, as tfdbg of Python does: the health modes
        // floats, shape and numerics numbers and bool, no-tensor all. Never a
        // reference, a resource or a variant, nor an output of an op of control
        // flow, such as Switch or Enter: a probe after one could be in a frame of a
        // loop.
        bool Takes(int mode, TF_Output output) const;

        // Adds the probe of `mode` after `output`, named `name`, with `id` as its
        // tensor_id, and returns its output: a vector of doubles, as the mode lays
        // it out. For no-tensor, `output` itself. Throws tf::Error.
        TF_Output Add(
            TF_Graph* graph,
            TF_Output output,
            int mode,
            int id,
            const std::string& name
        ) const;

      private:
        // The ops of the probe numerics, each named <prefix>/<name>.
        class Ops;

        static bool Floating(TF_DataType type);

        static bool Numeric(TF_DataType type);

        static bool ControlFlow(const std::string& op);

        static TF_Operation* Finish(TF_OperationDescription* description, const std::string& name);

        // The probe numerics after `output`: the sum of shape, then the least, the
        // greatest and the mean of its values but NaN, and its counts of NaN and of
        // Inf, as doubles.
        static TF_Output Numerics(
            TF_Graph* graph,
            TF_Output output,
            int id,
            const std::string& name
        );
    };

}
