// What a run asks the session for, and where the tensor of each output is in
// what it gives: with --stat, the sum of an output in place of its value.

#pragma once

#include <cstddef>
#include <vector>

#include "tensorflow/c/c_api.h"

namespace empiric::cmd::empiric::handlers::node {

struct RunFetches {
    std::vector<TF_Output> asked;
    std::vector<size_t> at; // of each output, its place in asked
    std::vector<bool> untaken; // of each output: the mode of --stat does not take it
    int summing = 0; // the mode of --stat, 0 without it
};

} // namespace empiric::cmd::empiric::handlers::node
