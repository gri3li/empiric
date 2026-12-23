// The values fed to a run.

#pragma once

#include <vector>

#include "tensor/tensor.h"
#include "tensorflow/c/c_api.h"

namespace empiric {

struct NodeRunInputs {
    std::vector<TF_Output> fed;
    std::vector<tensor::Tensor> values; // a value for each of fed
};

} // namespace empiric
