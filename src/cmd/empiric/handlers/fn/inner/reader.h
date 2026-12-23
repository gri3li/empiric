// The functions of the library of a graph, as the commands of empiric fn read
// them.

#pragma once

#include <filesystem>
#include <string>

#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

class Reader {
public:
    // The function of `def` named `name`; none if it has not one.
    const tensorflow::FunctionDef*
    Find(const tensorflow::GraphDef& def, const std::string& name) const;

    // As Find(), but a function that is not there is an error, named as
    // `given`.
    const tensorflow::FunctionDef&
    Get(const tensorflow::GraphDef& def, const std::string& name, const std::string& given) const;

    // The file of what calls a function, as definition::Callers() names it: y,
    // g:mul; a gradient has none, "".
    std::string
    CallerFile(const std::filesystem::path& root, const std::string& caller, bool relative) const;
};

} // namespace empiric::cmd::empiric::handlers::fn
