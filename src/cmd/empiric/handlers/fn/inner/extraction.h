// A graph with a function made of a part of it, as empiric fn mk --from and
// --from-loop make it, and what changed.

#pragma once

#include <string>
#include <vector>

#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

struct Extraction {
    tensorflow::GraphDef def; // the graph with the function
    // What changed in it, a line each: "mk <file>", "ch <file>", "rm <file>",
    // relative to the root.
    std::vector<std::string> changes;
};

} // namespace empiric::cmd::empiric::handlers::fn
