// The OpDef of an op in a graph: what a node of it takes.

#pragma once

#include <string>
#include <vector>

#include "inner/op/registry.h"
#include "tensorflow/core/framework/graph.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiric::inner::attr {

    class OpDefReader {
      public:
        // `registry` must outlive the reader.
        explicit OpDefReader(const ::empiric::inner::op::Registry& registry)
            : registry_(registry) {}

        // The signature of the function of `graph` of that name, which is an
        // OpDef, or else of the registry. So a node that calls a function is made
        // and changed as one of an op.
        tensorflow::OpDef Read(const std::string& op, const tensorflow::GraphDef& graph) const;

        // The attributes of `def` that TensorFlow infers from the inputs: the
        // types and the sizes of its arguments, such as T and N of AddN.
        static std::vector<std::string> Inferred(const tensorflow::OpDef& def);

      private:
        const ::empiric::inner::op::Registry& registry_;
    };

}
