// A tensor into a file, as empiric node run --output x=@file writes it, by the
// extension of the file:
//
//   .npy   the format of NumPy: np.load("x.npy")
//   .pb    a TensorProto in the binary format of protobuf, as SerializeTensor
//          writes it: tf.io.parse_tensor(open("x.pb", "rb").read(), tf.float64)

#pragma once

#include <string>
#include <string_view>

#include "tensorflow/c/c_api.h"

namespace empiric::inner::tensor {

    class Writer {
      public:
        // Whether `path` names a file of a tensor: it ends in .npy or .pb.
        static bool IsFile(const std::string& path);

        // The type of NumPy of a type of TensorFlow, little-endian as the machines
        // TensorFlow runs on: "<f8" for DT_DOUBLE. "" for none.
        static std::string_view NpyType(TF_DataType type);

        // Writes `tensor` to `path`, as Npy() or Proto() by the extension. Throws
        // std::invalid_argument for another extension, or as Npy(), and
        // std::runtime_error when the file cannot be written.
        void Save(const TF_Tensor* tensor, const std::string& path) const;

        // The bytes of `tensor` in the format of NumPy, version 1.0: a header with
        // its type, little-endian, and its shape, in the order of C, then its
        // elements as they are. Throws std::invalid_argument for a type NumPy has
        // no fixed size for, as a string, and for one it has not, as bfloat16.
        std::string Npy(const TF_Tensor* tensor) const;

        // The bytes of `tensor` as a TensorProto: its type, its shape, and its
        // elements in tensor_content, or in string_val for strings. Any type.
        std::string Proto(const TF_Tensor* tensor) const;

      private:
        static std::string TypeName(const TF_Tensor* tensor);
    };

}
