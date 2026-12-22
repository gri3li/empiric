// Two tensors compared element by element, a column at a time, as numpy.isclose
// compares them: for empiric tensor diff.
//
//   column  max      at   mean     rel      differ  nan
//   1       0.0031   417  2e-05    0.012    35      0

#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "tensorflow/c/c_api.h"

namespace empiric::tensor {

// What differs in one column: the slice of the tensors at one index of the
// axis of the columns.
struct Column {
    std::int64_t index = 0; // along the axis of the columns
    double max = 0; // the greatest |a - b|
    std::vector<std::int64_t> at; // the index of it, but the column; empty for none
    double mean = 0; // the mean |a - b|, NaN when every value is NaN
    double rel = 0; // the greatest |a - b| / |b|; inf where b is 0 and a is not
    std::int64_t differ = 0; // the values that are not close
    std::int64_t nan = 0; // the values that are NaN in one tensor only
};

// The comparison of two tensors of one shape.
struct Diff {
    std::vector<std::int64_t> shape;
    TF_DataType a_type = TF_FLOAT;
    TF_DataType b_type = TF_FLOAT;
    std::int64_t values = 0;
    std::int64_t differ = 0; // of all the columns
    std::vector<Column> columns;
};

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
);

} // namespace empiric::tensor
