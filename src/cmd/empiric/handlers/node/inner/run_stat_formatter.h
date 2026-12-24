// The sum of an output that empiric node run --stat prints in place of its
// value, a line an output:
//
//   market/sigma:0  type double  shape [9900]  size 9900  min 0.0014  max 0.96  mean 0.17  nan 0  inf 0
//
// With --color, the labels as they are, the values painted, - faint.

#pragma once

#include <string>
#include <vector>

#include "inner/probe/converter.h"
#include "inner/probe/mode.h"
#include "inner/text/colorizer.h"
#include "tensorflow/c/c_api.h"

namespace empiric::cmd::empiric::handlers::node {

    class RunStatFormatter {
      public:
        // The mode of --stat when it has no value: numerics.
        static const char kDefault[];

        // The modes of --stat: those of the probes but no-tensor, which sums
        // nothing up, and numerics, ours, the default.
        static const std::vector<::empiric::inner::probe::Mode>& Modes();

        // `colorizer` must outlive the formatter.
        explicit RunStatFormatter(const ::empiric::inner::text::Colorizer& colorizer)
            : colorizer_(colorizer) {}

        // The line of the output `name` from the fields of its sum.
        std::string Line(
            const std::string& name,
            const std::vector<::empiric::inner::probe::Field>& fields
        ) const;

        // The line of an output that `mode` does not take, a string for numerics:
        // its type, told by the graph, and why there is no sum.
        std::string Untaken(
            const std::string& name,
            TF_DataType type,
            const std::string& mode
        ) const;

      private:
        std::string Value(const std::string& value) const;

        const ::empiric::inner::text::Colorizer& colorizer_;
    };

}
