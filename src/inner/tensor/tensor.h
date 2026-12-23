// A tensor of the C API of TensorFlow, owned.

#pragma once

#include <memory>

#include "tensorflow/c/c_api.h"

namespace empiric::inner::tensor {

// Freed with TF_DeleteTensor.
using Tensor = std::unique_ptr<TF_Tensor, decltype(&TF_DeleteTensor)>;

} // namespace empiric::inner::tensor
