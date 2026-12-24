// The comparison of two tensors, as Comparer makes it, a column at a time:
//
//   column  max      at   mean     rel      differ  nan
//   1       0.0031   417  2e-05    0.012    35      0

#pragma once

#include <cstdint>
#include <vector>

#include "tensorflow/c/c_api.h"

namespace empiric::inner::tensor {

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

}
