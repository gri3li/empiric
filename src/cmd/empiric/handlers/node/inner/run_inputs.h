// The values fed to a run.

#pragma once

#include <vector>

#include "inner/tensor/tensor.h"
#include "tensorflow/c/c_api.h"

namespace empiric::cmd::empiric::handlers::node {

struct RunInputs {
    std::vector<TF_Output> fed;
    std::vector<::empiric::inner::tensor::Tensor> values; // a value for each of fed
};

} // namespace empiric::cmd::empiric::handlers::node
