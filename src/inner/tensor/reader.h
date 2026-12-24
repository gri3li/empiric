// A tensor from a file, as empiric node run -i x=@file and tensor diff read
// it, of .npy or .pb, as Writer writes them. Each method throws
// std::invalid_argument for another extension or a bad file, with why.

#pragma once

#include <cstdint>
#include <string>
#include <string_view>
#include <vector>

#include "inner/tensor/tensor.h"
#include "tensorflow/c/c_api.h"

namespace empiric::inner::tensor {

    class Reader {
      public:
        // The tensor in `path`, as FromNpy() or FromProto() by the extension.
        // Throws std::runtime_error when the file cannot be read.
        Tensor Load(const std::string& path) const;

        // The tensor in `bytes` of NumPy, versions 1 to 3, as Writer and np.save
        // write it: little-endian or of one byte, in the order of C.
        Tensor FromNpy(const std::string& bytes) const;

        // The tensor in `bytes` of a TensorProto: its elements in tensor_content,
        // in string_val, or in float_val, double_val, int_val, int64_val or
        // bool_val, one for all of them too, as Python makes a small one.
        Tensor FromProto(const std::string& bytes) const;

      private:
        // The type of TensorFlow of a type of NumPy, without its byte order: "f8"
        // is TF_DOUBLE.
        static TF_DataType TypeOfNpy(std::string_view type);

        // The value of `key` in the header of a .npy, a dict of Python:
        // {'descr': '<f8', 'fortran_order': False, 'shape': (3,), }.
        static std::string HeaderValue(const std::string& header, const std::string& key);

        // The dimensions of a shape of Python: "3," gives {3}, "2, 3" {2, 3}, "" {}.
        static std::vector<std::int64_t> ShapeOf(const std::string& text);

        static std::int64_t Count(const std::vector<std::int64_t>& dims);

        // A tensor of `type` and `dims` with room for its elements, not set.
        static Tensor Allocate(TF_DataType type, const std::vector<std::int64_t>& dims);

        // Sets the elements of `tensor` from `values` of a TensorProto: as many, or
        // one for all. Whether there were such values.
        template <typename T, typename Values>
        static bool FillFrom(TF_Tensor* tensor, const Values& values);
    };

}
