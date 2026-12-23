// The example of empiric op show: a command of empiric node mk that makes a
// node of the op, with an --input for each input and an --attr for each
// attribute it needs and TensorFlow does not infer.

#pragma once

#include <string>

#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiric::handlers::op {

class ExampleBuilder {
public:
    std::string Build(const tensorflow::OpDef& def) const;
};

} // namespace empiric::cmd::empiric::handlers::op
