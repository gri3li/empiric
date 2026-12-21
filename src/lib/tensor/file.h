// A tensor in a file, as empiric node run --output x=@file writes it and
// -i x=@file reads it, by the extension of the file:
//
//   .npy   the format of NumPy: np.load("x.npy")
//   .pb    a TensorProto in the binary format of protobuf, as SerializeTensor
//          writes it: tf.io.parse_tensor(open("x.pb", "rb").read(), tf.float64)

#pragma once

#include <string>

#include "tensor/tensor.h"
#include "tensorflow/c/c_api.h"

namespace empiric::tensor {

// Whether `path` names a file Save() writes: it ends in .npy or .pb.
bool IsFile(const std::string& path);

// The bytes of `tensor` in the format of NumPy, version 1.0: a header with
// its type, little-endian, and its shape, in the order of C, then its
// elements as they are. Throws std::invalid_argument for a type NumPy has no
// fixed size for, as a string, and for one it has not, as bfloat16.
std::string Npy(const TF_Tensor* tensor);

// The bytes of `tensor` as a TensorProto: its type, its shape, and its
// elements in tensor_content, or in string_val for strings. Any type.
std::string Proto(const TF_Tensor* tensor);

// Writes `tensor` to `path`, as Npy() or Proto() by the extension. Throws
// std::invalid_argument for another extension, or as Npy(), and
// std::runtime_error when the file cannot be written.
void Save(const TF_Tensor* tensor, const std::string& path);

// The tensor in `bytes` of NumPy, versions 1 to 3, as Npy() writes it and
// np.save: little-endian or of one byte, in the order of C. Throws
// std::invalid_argument for another, with why.
Tensor FromNpy(const std::string& bytes);

// The tensor in `bytes` of a TensorProto: its elements in tensor_content, in
// string_val, or in float_val, double_val, int_val, int64_val or bool_val,
// one for all of them too, as Python makes a small one. Throws
// std::invalid_argument for another.
Tensor FromProto(const std::string& bytes);

// Reads the tensor in `path`, as FromNpy() or FromProto() by the extension.
// Throws std::invalid_argument for another extension or a bad file, and
// std::runtime_error when the file cannot be read.
Tensor Load(const std::string& path);

} // namespace empiric::tensor
