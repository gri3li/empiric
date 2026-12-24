// A tensor as text: one format for all that empiric shows, such as a value in
// resources/ or the result of a run.
//
//   a scalar   6
//   a vector   [1 2 3]
//   a matrix   [[1 2]
//               [3 4]]
//
// A number is the shortest text that reads back as the same number: 1 for 1.0,
// 0.1 for 0.1f. A bool is true or false; a string is in double quotes, with the
// escapes of C.

#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

#include "tensorflow/c/c_api.h"

namespace empiric::inner::tensor {

    class Formatter {
      public:
        // The text of `tensor`, with a line feed at the end. Throws tf::Error for a
        // type it cannot show, such as DT_HALF.
        std::string Format(const TF_Tensor* tensor) const;

        // The text of each slice of `tensor` along its first dimension, on one line
        // and without a line feed: [[1 2] [3 4]] gives "[1 2]" and "[3 4]", and a
        // vector gives its elements. A scalar gives itself. For the rows of a
        // table, a key and its value.
        std::vector<std::string> Rows(const TF_Tensor* tensor) const;

      private:
        // The text of the element i of a tensor.
        using Element = std::function<std::string(std::int64_t)>;

        template <typename T>
        static Element Numbers(const TF_Tensor* tensor);

        // A string in double quotes: a quote, a backslash and a byte that is not
        // printable are escaped, as in C.
        static std::string Quoted(const char* data, std::size_t size);

        static Element ElementOf(const TF_Tensor* tensor);

        // Appends the elements from `first` of the dimension `d` and those under
        // it, as nested brackets. A line of a matrix starts under the one above it,
        // unless `one_line`.
        static void Append(
            std::string& text,
            const Element& element,
            const std::vector<std::int64_t>& dims,
            std::size_t d,
            std::int64_t first,
            bool one_line
        );

        static std::vector<std::int64_t> Dims(const TF_Tensor* tensor);
    };

}
