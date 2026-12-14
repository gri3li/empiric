// A tensor as text: one format for what empiric shows, such as a value in
// resources/ or the result of a run.
//
//   a scalar   6
//   a vector   [1 2 3]
//   a matrix   [[1 2]
//               [3 4]]

#pragma once

#include <memory>
#include <string>
#include <vector>

#include "tensorflow/c/c_api.h"

namespace empiric::tensor {

// The text of `tensor`, with a line feed at the end. A number is the shortest
// text that reads back as the same number; a bool is true or false; a string
// is in double quotes, with the escapes of C. Throws tf::Error for a type it
// cannot show, such as DT_HALF.
std::string Text(const TF_Tensor* tensor);

// The text of each slice of `tensor` along its first dimension, on one line
// and without a line feed: [[1 2] [3 4]] gives "[1 2]" and "[3 4]", and a
// vector gives its elements. As Text() for the rest. A scalar gives itself.
std::vector<std::string> Rows(const TF_Tensor* tensor);

// A tensor owned: freed with TF_DeleteTensor.
using Tensor = std::unique_ptr<TF_Tensor, decltype(&TF_DeleteTensor)>;

// The tensor of `type` that `text` writes, in the format of Text() or with
// commas: "3", "1,2,3", "[1 2 3]", "[[1,2],[3,4]]". Its shape is the one of
// the brackets; a text with commas but no brackets is a vector. A string is in
// double quotes, with the escapes of Text(), or, alone and not in brackets,
// the text as it is: hello world. A bool is true, false, 1 or 0. Throws
// std::invalid_argument for a text that is not one.
Tensor Parse(const std::string& text, TF_DataType type);

} // namespace empiric::tensor
