// A function changed as the commands of empiric fn change it: its arguments and
// ret from the command line, and the graph with the change checked.

#pragma once

#include <functional>
#include <string>
#include <vector>

#include "cmd/empiric/inner/attr/body_builder.h"
#include "inner/definition/function_checker.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

    class Editor {
      public:
        // What it takes must outlive it.
        Editor(
            const inner::attr::BodyBuilder& bodies,
            const ::empiric::inner::definition::FunctionChecker& function_checker
        )
            : bodies_(bodies)
            , function_checker_(function_checker) {}

        // An argument of the command line, name:type, as x:float or x:DT_FLOAT.
        // Throws CLI::ValidationError of `option`.
        tensorflow::OpDef::ArgDef ParseArg(
            const std::string& option,
            const std::string& text
        ) const;

        // Sets the ret of `function` from `pairs`, output=input, each of an output
        // it has; an input is written as node mk reads it in a body, mul as
        // mul:z:0. Throws CLI::ValidationError of --ret.
        void SetRet(
            tensorflow::FunctionDef& function,
            const tensorflow::GraphDef& graph,
            const std::vector<std::string>& pairs
        ) const;

        // `def` with `edit`, checked as empiricd checks a change of the function
        // `name`: the structure, the whole graph, then the function by a call of
        // its own. Throws std::runtime_error, or tf::Error, with why.
        tensorflow::GraphDef Checked(
            const tensorflow::GraphDef& def,
            const std::string& name,
            const std::function<void(tensorflow::GraphDef&)>& edit
        ) const;

      private:
        const inner::attr::BodyBuilder& bodies_;
        const ::empiric::inner::definition::FunctionChecker& function_checker_;
    };

}
