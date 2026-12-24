// A sum of a probe as named fields.

#pragma once

#include <string>
#include <vector>

#include "tensorflow/c/c_api.h"

namespace empiric::inner::probe {

    // A part of a sum, named: "size" and "5", "min" and "0.25".
    struct Field {
        std::string name;
        std::string value;
    };

    class Converter {
      public:
        // The fields of `sum`, the output of the probe of `mode`, in the order it
        // lays them out:
        //
        //   curt-health      inf or nan (yes or no)
        //   concise-health   size, -inf, +inf, nan
        //   full-health      type, rank, size, -inf, +inf, nan, negative, zero,
        //                    positive
        //   shape            type, shape, size
        //   numerics         type, shape, size, min, max, mean, nan, inf
        //
        // negative, zero and positive count the finite values: an Inf is in -inf or
        // +inf. A shape is as a tensor is shown, [2 3], [] for a scalar, its last
        // six dimensions after "…" for more. min, max and mean are "-" when there
        // is no value but NaN. Throws std::invalid_argument for no-tensor, another
        // mode, or a sum of another size.
        std::vector<Field> Convert(int mode, const TF_Tensor* sum) const;

      private:
        // The size of the sum of shape: id, dtype, rank, size, six dimensions.
        static constexpr int kShapeSize = 10;

        // A number of a sum as text: a count as an integer, 5; another as the
        // shortest text that reads back as it, 0.25.
        static std::string Number(double value);

        static std::string TypeName(double value);

        // The shape in `sum`, laid out as the sum of shape: [2 3], its last six
        // dimensions after "…" for more.
        static std::string ShapeText(const double* sum);
    };

}
