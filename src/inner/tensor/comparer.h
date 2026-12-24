// Two tensors compared element by element, as numpy.isclose compares them.

#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include "inner/tensor/diff.h"
#include "tensorflow/c/c_api.h"

namespace empiric::inner::tensor {

    class Comparer {
      public:
        // Compares `a` with `b`, b the reference, as numpy.isclose(a, b): a value is
        // close when |a - b| <= atol + rtol * |b|. NaN in both is close, in one only
        // is not, and counts in `nan`; an inf is close to the same inf only. The
        // columns are along `axis`, negative from the last: the last by default for a
        // rank of 2 and more, and one column of all the values for a vector or a
        // scalar. The types may differ: each value is compared as a double. Throws
        // std::invalid_argument for shapes that differ, an axis out of the rank, or a
        // type that is not a number or a bool, such as a string.
        Diff Compare(
            const TF_Tensor* a,
            const TF_Tensor* b,
            double atol,
            double rtol,
            std::optional<int> axis
        ) const;

      private:
        // A reader of the elements of a type as doubles.
        using ElementReader = double (*)(const TF_Tensor*, std::int64_t);

        // The dimensions of `tensor`.
        static std::vector<std::int64_t> ShapeOf(const TF_Tensor* tensor);

        // A shape as text: [2 3], [] for a scalar.
        static std::string ShapeText(const std::vector<std::int64_t>& shape);

        // The element `i` of `tensor` as a double; the type is checked before.
        template <typename T>
        static double At(const TF_Tensor* tensor, std::int64_t i);

        // Throws std::invalid_argument for a type that is not a number or a bool.
        static ElementReader ReaderOf(TF_DataType type);
    };

}
