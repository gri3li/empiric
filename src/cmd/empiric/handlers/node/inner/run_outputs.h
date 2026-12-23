// What a run of a node fetches, and where each output goes.

#pragma once

#include <string>
#include <vector>

#include "tensorflow/c/c_api.h"

namespace empiric::cmd::empiric::handlers::node {

struct RunOutputs {
    std::vector<TF_Output> fetches;
    std::vector<TF_Operation*> targets; // run, not fetched
    // The files of each fetch, none for one printed.
    std::vector<std::vector<std::string>> files;
};

} // namespace empiric::cmd::empiric::handlers::node
