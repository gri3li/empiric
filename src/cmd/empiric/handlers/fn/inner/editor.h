// A function changed as the commands of empiric fn change it: its arguments and
// ret from the command line, and the graph with the change checked.

#pragma once

#include <functional>
#include <string>
#include <vector>

#include "cmd/empiric/inner/attr/body_builder.h"
#include "cmd/empiric/inner/graph/edit_checker.h"
#include "inner/log/logger.h"
#include "tensorflow/core/framework/function.pb.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiric::handlers::fn {

    class Editor {
      public:
        // What it takes must outlive it.
        Editor(
            const inner::attr::BodyBuilder& bodies,
            const inner::graph::EditChecker& edits,
            const ::empiric::inner::log::Logger& logger
        )
            : bodies_(bodies)
            , edits_(edits)
            , logger_(logger) {}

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

        // Checks `edit` of the function `name` of `def`: whether it can be made, and
        // what it breaks, in the function or in what calls it. What is broken
        // elsewhere does not matter. Throws std::runtime_error with why it cannot be
        // made. What it breaks is a note of `dry_run`; empiricd refuses such an edit,
        // so without it that throws too.
        void Check(
            const tensorflow::GraphDef& def,
            const std::string& name,
            const std::function<void(tensorflow::GraphDef&)>& edit,
            bool dry_run
        ) const;

      private:
        const inner::attr::BodyBuilder& bodies_;
        const inner::graph::EditChecker& edits_;
        const ::empiric::inner::log::Logger& logger_;
    };

}
