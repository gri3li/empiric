#include "inner/tensor/comparer.h"

#include <cmath>
#include <cstring>
#include <limits>
#include <stdexcept>

#include "tensorflow/core/framework/types.h"

namespace empiric::inner::tensor {

    Diff Comparer::Compare(
        const TF_Tensor* a,
        const TF_Tensor* b,
        double atol,
        double rtol,
        std::optional<int> axis
    ) const {
        Diff diff;
        diff.shape = ShapeOf(a);
        if (diff.shape != ShapeOf(b)) {
            throw std::invalid_argument(
                "the shapes differ: " + ShapeText(diff.shape) + " and " + ShapeText(ShapeOf(b))
            );
        }
        diff.a_type = TF_TensorType(a);
        diff.b_type = TF_TensorType(b);
        const ElementReader read_a = ReaderOf(diff.a_type);
        const ElementReader read_b = ReaderOf(diff.b_type);
        const int rank = static_cast<int>(diff.shape.size());

        // The axis of the columns, or none for one column of all the values.
        std::optional<int> along;
        if (axis) {
            along = *axis < 0 ? *axis + rank : *axis;
            if (*along < 0 || *along >= rank) {
                throw std::invalid_argument(
                    "axis " + std::to_string(*axis) + ": out of the rank " + std::to_string(rank) +
                    " of " + ShapeText(diff.shape)
                );
            }
        } else if (rank >= 2) {
            along = rank - 1;
        }
        std::int64_t count = 1;
        for (const std::int64_t dim : diff.shape) {
            count *= dim;
        }
        diff.values = count;
        const std::int64_t columns = along ? diff.shape[static_cast<size_t>(*along)] : 1;
        std::int64_t inner = 1; // the elements of one step along the axis
        for (int i = along ? *along + 1 : rank; i < rank; ++i) {
            inner *= diff.shape[static_cast<size_t>(i)];
        }
        diff.columns.resize(static_cast<size_t>(columns));
        std::vector<std::int64_t> where(static_cast<size_t>(columns), -1); // the flat index of max
        std::vector<std::int64_t> counted(static_cast<size_t>(columns), 0);
        std::vector<double> sums(static_cast<size_t>(columns), 0);
        for (std::int64_t c = 0; c < columns; ++c) {
            diff.columns[static_cast<size_t>(c)].index = c;
        }

        for (std::int64_t i = 0; i < count; ++i) {
            const auto c = static_cast<size_t>(along ? (i / inner) % columns : 0);
            Column& column = diff.columns[c];
            const double x = read_a(a, i);
            const double y = read_b(b, i);
            if (std::isnan(x) || std::isnan(y)) {
                if (std::isnan(x) != std::isnan(y)) {
                    ++column.nan;
                    ++column.differ;
                }
                continue;
            }
            const double d = x == y ? 0 : std::fabs(x - y); // inf - inf of one sign is 0
            if (!(d <= atol + rtol * std::fabs(y))) {
                ++column.differ;
            }
            sums[c] += d;
            ++counted[c];
            if (d > column.max) {
                column.max = d;
                where[c] = i;
            }
            const double rel = d == 0 ? 0
                : y == 0              ? std::numeric_limits<double>::infinity()
                                      : d / std::fabs(y);
            if (rel > column.rel) {
                column.rel = rel;
            }
        }

        for (size_t c = 0; c < diff.columns.size(); ++c) {
            Column& column = diff.columns[c];
            column.mean = counted[c] > 0 ? sums[c] / static_cast<double>(counted[c])
                                         : std::numeric_limits<double>::quiet_NaN();
            diff.differ += column.differ;
            if (where[c] < 0) {
                continue;
            }
            // The index of the greatest difference, in each axis but the column.
            std::int64_t rest = where[c];
            std::vector<std::int64_t> index(static_cast<size_t>(rank));
            for (int k = rank - 1; k >= 0; --k) {
                const std::int64_t dim = diff.shape[static_cast<size_t>(k)];
                index[static_cast<size_t>(k)] = rest % dim;
                rest /= dim;
            }
            for (int k = 0; k < rank; ++k) {
                if (!along || k != *along) {
                    column.at.push_back(index[static_cast<size_t>(k)]);
                }
            }
        }

        return diff;
    }

    std::vector<std::int64_t> Comparer::ShapeOf(const TF_Tensor* tensor) {
        std::vector<std::int64_t> shape;
        shape.reserve(static_cast<size_t>(TF_NumDims(tensor)));
        for (int i = 0; i < TF_NumDims(tensor); ++i) {
            shape.push_back(TF_Dim(tensor, i));
        }

        return shape;
    }

    std::string Comparer::ShapeText(const std::vector<std::int64_t>& shape) {
        std::string text = "[";
        for (size_t i = 0; i < shape.size(); ++i) {
            text += (i > 0 ? " " : "") + std::to_string(shape[i]);
        }

        return text + "]";
    }

    template <typename T>
    double Comparer::At(const TF_Tensor* tensor, std::int64_t i) {
        T value;
        std::memcpy(
            &value,
            static_cast<const char*>(TF_TensorData(tensor)) +
                i * static_cast<std::int64_t>(sizeof(T)),
            sizeof(T)
        );

        return static_cast<double>(value);
    }

    Comparer::ElementReader Comparer::ReaderOf(TF_DataType type) {
        switch (type) {
            case TF_FLOAT:
                return &At<float>;
            case TF_DOUBLE:
                return &At<double>;
            case TF_INT8:
                return &At<std::int8_t>;
            case TF_INT16:
                return &At<std::int16_t>;
            case TF_INT32:
                return &At<std::int32_t>;
            case TF_INT64:
                return &At<std::int64_t>;
            case TF_UINT8:
                return &At<std::uint8_t>;
            case TF_UINT16:
                return &At<std::uint16_t>;
            case TF_UINT32:
                return &At<std::uint32_t>;
            case TF_UINT64:
                return &At<std::uint64_t>;
            case TF_BOOL:
                return &At<bool>;
            default:
                throw std::invalid_argument(
                    "a tensor of " +
                    tensorflow::DataTypeString(static_cast<tensorflow::DataType>(type)) +
                    ": only numbers and bools compare, such as float or int32"
                );
        }
    }

}
