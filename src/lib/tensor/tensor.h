// A tensor as text: one format for what tfvfs shows, such as a value in
// resources/ or the result of a run.
//
//   a scalar   6
//   a vector   [1 2 3]
//   a matrix   [[1 2]
//               [3 4]]

#pragma once

#include <string>

#include "tensorflow/c/c_api.h"

namespace tfvfs::tensor {

// The text of `tensor`, with a line feed at the end. A number is the shortest
// text that reads back as the same number; a bool is true or false; a string
// is in double quotes, with the escapes of C. Throws tf::Error for a type it
// cannot show, such as DT_HALF.
std::string Text(const TF_Tensor* tensor);

} // namespace tfvfs::tensor
