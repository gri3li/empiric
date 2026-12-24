// What a node tells of its output, as text.

#pragma once

#include <map>
#include <optional>
#include <string>

#include "inner/op/registry.h"
#include "tensorflow/core/framework/node_def.pb.h"
#include "tensorflow/core/framework/op_def.pb.h"

namespace empiric::cmd::empiric::handlers::node {

    class OutputFormatter {
      public:
        // `registry` must outlive the formatter.
        explicit OutputFormatter(const ::empiric::inner::op::Registry& registry)
            : registry_(registry) {}

        // The type of output 0, by the OpDef of its op and its attributes: float of
        // a Mul of T float, resource of a VarHandleOp; "" for an op with no
        // outputs, or one TensorFlow does not know.
        std::string Type(const tensorflow::NodeDef& node) const;

        // The shape of the output, by its attribute `shape`, as text of
        // inner/tensor/: [2 3], [? 3] for an unknown size, [] for a scalar, ? for
        // an unknown rank; "" when it has none, or its output has no type or is a
        // resource, whose `shape` is of the value it holds.
        std::string Shape(const tensorflow::NodeDef& node) const;

      private:
        const ::empiric::inner::op::Registry& registry_;
        // The OpDef of each op, asked once.
        mutable std::map<std::string, std::optional<tensorflow::OpDef>> defs_;
    };

}
