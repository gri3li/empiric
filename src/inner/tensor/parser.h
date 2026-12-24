// A tensor from its text, in the format of Formatter or with commas: "3",
// "1,2,3", "[1 2 3]", "[[1,2],[3,4]]".

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "inner/tensor/tensor.h"
#include "tensorflow/c/c_api.h"

namespace empiric::inner::tensor {

    class Parser {
      public:
        // The tensor of `type` that `text` writes. Its shape is the one of the
        // brackets; a text with commas but no brackets is a vector. A string is in
        // double quotes, or, alone and not in brackets, the text as it is: hello
        // world. A bool is true, false, 1 or 0. Throws std::invalid_argument for a
        // text that is not one, with where.
        Tensor Parse(const std::string& text, TF_DataType type) const;

      private:
        // A text parsed: an element, or a list of them in brackets.
        struct Item {
            bool list = false;
            std::string atom; // an element, unquoted
            std::vector<Item> items; // of a list
        };

        // The place in a text that is parsed.
        class Cursor;

        // The dimensions of `item`, checked to be the same in every list of a
        // level; its elements in order go to `atoms`.
        static void Shape(
            const Item& item,
            std::size_t d,
            std::vector<std::int64_t>& dims,
            std::vector<std::string>& atoms
        );

        template <typename T>
        static void FillNumbers(TF_Tensor* tensor, const std::vector<std::string>& atoms);
    };

}
